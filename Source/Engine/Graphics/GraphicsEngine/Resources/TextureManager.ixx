module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.TextureManager;

import Engine.Graphics.Texture;
import Engine.Graphics.Utils;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export enum class ETextureInstance
  {
    Undefined,
    
    ScreenSpaceTextMsaa,
    ScreenSpaceTextResolveTexture,

    // Backing scene depth-stencil attachment, exposed for HZB generation.
    SceneDepth,

    // Backing HDR color attachment the scene renders into before post-processing.
    SceneColor,

    // View-space normals (packed) rendered alongside the scene, consumed by SSAO.
    SceneNormals,

    // Backing motion vector attachment (screen-space pixel offsets), filled by the scene passes.
    SceneMotionVectors,

    // Display-size HDR color written by the temporal upscaler (DLSS) when active.
    UpscaledColor,

    // Previous frame's screen-space ambient occlusion (R8, display-sized to cover
    // any render size); written by SsaoPass at the end of the frame, sampled by
    // the scene draws of the next frame. First/resized frame reads stale data.
    SsaoHistory,

    // XeGTAO working set (render-sized, resized together with SsaoHistory):
    // linearized view-space depth pyramid (5 mips), packed AO terms and edges.
    XegtaoDepth,
    XegtaoAO,
    XegtaoAOPong,
    XegtaoEdges,

    // FidelityFX-CACAO working set (derived sizes, see resizeRenderTextures):
    // deinterleaved depth pyramid, normals, ping/pong AO and unread dummies
    // (importance map + load counter are bound but unused below HIGHEST).
    CacaoDepth,
    CacaoNormals,
    CacaoAOPing,
    CacaoAOPong,
    CacaoImportance,
    CacaoLoadCounter,

    // Fixed-size sun shadow depth map, rendered by SunShadowPass and sampled
    // by the scene passes within the same frame.
    SunShadowMap,

    // Unused color targets for the shadow framebuffers: the depth pixel shaders
    // export color + motion, and pipelines require matching attachments.
    SunShadowDummy0,
    SunShadowDummy1,

    // Local shadow atlas (spots + dual-paraboloid points), same pattern as sun.
    LocalShadowAtlas,

    // Unused color targets for the atlas framebuffer: the depth pixel shaders
    // export color + motion, and pipelines require matching attachments.
    LocalShadowDummy0,
    LocalShadowDummy1,
  };

  export class CTextureManager
  {
  public:
    CTextureManager(nvrhi::DeviceHandle, const dx12::CD3D12FrameManager&);

    const CTexture& texture(ETextureInstance instance) const { return m_textures.at(instance); }
    CTexture& texture(ETextureInstance instance) { return m_textures.at(instance); }

    void resizeWindowTextures()
    {
      const auto& window = m_frameManager.currentFrameBufferDimensions();
      const uint32 width = static_cast<uint32>(window.width);
      const uint32 height = static_cast<uint32>(window.height);
      auto& msaaTexture = m_textures.at(ETextureInstance::ScreenSpaceTextMsaa);
      auto& resolveTexture = m_textures.at(ETextureInstance::ScreenSpaceTextResolveTexture);

      if (msaaTexture.width() == width && msaaTexture.height() == height)
        return;

      msaaTexture.resize(width, height);
      resolveTexture.resize(width, height);
    }

    void resizeRenderTextures()
    {
      // SSAO works in render (pre-upscale) size so dispatch, texture and sampling
      // domains always match; stale regions would otherwise show as bands.
      const auto renderWidth  = static_cast<uint32>(m_frameManager.renderWidth());
      const auto renderHeight = static_cast<uint32>(m_frameManager.renderHeight());
      if (renderWidth == 0 || renderHeight == 0)
        return;
      auto& ssaoTexture = m_textures.at(ETextureInstance::SsaoHistory);
      if (ssaoTexture.width() != renderWidth || ssaoTexture.height() != renderHeight)
        ssaoTexture.resize(renderWidth, renderHeight);
      // XeGTAO works in the same domain; its pyramid keeps full mip levels.
      for (const auto instance : {ETextureInstance::XegtaoDepth, ETextureInstance::XegtaoAO,
                                  ETextureInstance::XegtaoAOPong, ETextureInstance::XegtaoEdges})
      {
        auto& texture = m_textures.at(instance);
        if (texture.width() != renderWidth || texture.height() != renderHeight)
          texture.resize(renderWidth, renderHeight);
      }
      // CACAO works on derived sizes (quarter deinterleaved buffers, eighth
      // importance dummy, single-pixel load counter dummy).
      const auto quarterWidth  = (renderWidth + 3) / 4;
      const auto quarterHeight = (renderHeight + 3) / 4;
      for (const auto instance : {ETextureInstance::CacaoDepth, ETextureInstance::CacaoNormals,
                                  ETextureInstance::CacaoAOPing, ETextureInstance::CacaoAOPong})
      {
        auto& texture = m_textures.at(instance);
        if (texture.width() != quarterWidth || texture.height() != quarterHeight)
          texture.resize(quarterWidth, quarterHeight);
      }
      auto resizeExact = [&](ETextureInstance instance, uint32 width, uint32 height)
      {
        auto& texture = m_textures.at(instance);
        if (texture.width() != width || texture.height() != height)
          texture.resize(width, height);
      };
      resizeExact(ETextureInstance::CacaoImportance, (quarterWidth + 1) / 2, (quarterHeight + 1) / 2);
      resizeExact(ETextureInstance::CacaoLoadCounter, 1, 1);
    }

    size_t totalMemoryBytes() const
    {
      size_t total = 0;
      for (const auto& [_, texture] : m_textures)
        total += textureMemoryBytes(texture.params());
      return total;
    }

    nvrhi::TextureHandle handle(ETextureInstance instance, size_t frameIndex) const
    {
      if (instance == ETextureInstance::SceneDepth)
        return m_frameManager.depthTexture(frameIndex);

      if (instance == ETextureInstance::SceneColor)
        return m_frameManager.sceneColorTexture(frameIndex);

      if (instance == ETextureInstance::SceneNormals)
        return m_frameManager.sceneNormalsTexture(frameIndex);

      if (instance == ETextureInstance::SceneMotionVectors)
        return m_frameManager.sceneMotionVectorsTexture(frameIndex);

      if (instance == ETextureInstance::UpscaledColor)
        return m_frameManager.upscaledColorTexture(frameIndex);

      auto& texture = m_textures.at(instance);
      const auto index     = texture.handleCount() == 1 ? 0 : frameIndex;
      return texture.handle(index);
    }

    nvrhi::IFramebuffer* sunShadowFramebuffer() const noexcept { return m_sunShadowFramebuffer.Get(); }
    nvrhi::IFramebuffer* localShadowFramebuffer() const noexcept { return m_localShadowFramebuffer.Get(); }
  
  private:
    nvrhi::DeviceHandle m_device;
    const dx12::CD3D12FrameManager& m_frameManager;
    FHashFlatMap<ETextureInstance, CTexture> m_textures;
    nvrhi::FramebufferHandle m_sunShadowFramebuffer;
    nvrhi::FramebufferHandle m_localShadowFramebuffer;
  };
}
