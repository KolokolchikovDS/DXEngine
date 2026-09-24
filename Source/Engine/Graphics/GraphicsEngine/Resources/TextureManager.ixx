module;
#include <nvrhi/nvrhi.h>
#include "Shared/EngineSettings.h"
#include <algorithm>
export module Engine.Graphics.TextureManager;

import Engine.Graphics.Texture;
import Engine.Graphics.Utils;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.Rtxdi;
import Engine.Graphics.Ddgi;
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

    // Sun shadow factor of the ray traced path (render-sized): 1 where the sun reaches the surface,
    // 0 where something opaque stands in the way. Traced and consumed within the same frame.
    RtShadow,

    // RTXDI local light importance sampling PDF: one texel per local light, laid out along a Z curve,
    // with the full mip chain the presampling descent walks. Sized from the sampling context, not
    // from the render size.
    RtxdiLocalLightPdf,

    // The direct lighting the resampling produces (render-sized): the scene shading reads it instead
    // of shading the sun and the local lights itself while the resampled direct light is on.
    RtDiLighting,

    // The probe volume of the DDGI passes: the irradiance and distance atlases the blending passes
    // write and the shading samples, the probe data and variability the SDK's kernel keeps beside
    // them, and the ray data the probe trace fills. Sizes come from CDdgiManager.
    DdgiIrradiance,
    DdgiDistance,
    DdgiProbeData,
    // The traced specular reflections, at half the render size (see the reflection pass).
    RtReflection,
    // The traced ambient occlusion, at half the render size (see the RtAO pass).
    RtAODenoised,
    RtAOHistory,
    RtAO,
    DdgiProbeVariability,
    DdgiProbeRayData,

    // XeGTAO working set (render-sized, resized together with SsaoHistory):
    // linearized view-space depth pyramid (5 mips), packed AO terms and edges.
    XegtaoDepth,
    XegtaoAO,
    XegtaoAOPong,
    XegtaoEdges,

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

    // Environment map baked from the equirectangular source: the base cube holds mip 0 only,
    // the radiance chain is prefiltered per roughness level, the irradiance cube the diffuse term.
    EnvironmentBase,
    EnvironmentRadiance,
    EnvironmentIrradiance,

    // Procedural atmosphere lookup tables (see the atmosphere passes): the transmittance table
    // is indexed by (height, view zenith cosine), the multiple scattering table by (sun zenith
    // cosine, altitude).
    AtmosphereTransmittance,
    AtmosphereMultiScattering,

    // Per frame sky of the current camera and sun, looked up by the background pass.
    AtmosphereSkyView,

    // Aerial perspective volume: in-scattered light and transmittance per froxel of the view
    // frustum, sampled by the fog pass with the screen position and the scene depth.
    AtmosphereAerialPerspective,

    // Procedural cloud noise, generated once on the GPU (see CloudsPass): the shape cube holds the
    // Perlin-Worley base noise in red and the Worley fbm octaves in green, blue and alpha, the
    // detail cube the high frequency noise that erodes the cloud edges.
    CloudNoiseShape,
    CloudNoiseDetail,

    // Procedural weather map: red is the coverage, green the cloud type and blue a finer coverage
    // variation, all raw noise fields that the march shapes into the density of the layer.
    CloudWeatherMap,

    // Cloud buffer of the march, render size divided by CLOUDS_RESOLUTION_DIVISOR: rgb carries the
    // light the clouds scatter toward the camera, alpha what they leave of everything behind them.
    CloudsColor,

    // The same buffer as it stood at the end of the previous frame: the march blends the new frame
    // into it, which is what averages the dithering of the march away.
    CloudsHistory,

    // What the sun light has left after the layer, one texel per column of the world square around
    // the camera the cloud shadows are drawn in (see the cloud shadow pass).
    CloudShadowMap,

    // Bloom pyramid, render size divided by BLOOM_RESOLUTION_DIVISOR: the down chain holds the bright
    // pass and its downsamples, the up chain the accumulation the tonemap adds to the scene color.
    BloomDown,
    BloomUp,

    // Copy of the opaque frame, taken before the transparent list is drawn: transmissive materials
    // read what is behind them from it (KHR_materials_transmission without a refraction pass).
    SceneColorCopy,

    // Ray tracing debug view: what the traced rays found, render sized. Written by the ray tracing
    // passes and presented as it is by the tonemap while its debug mode is active.
    RtDebug,

    // G-buffer surface inputs, render sized and owned by the frame manager (one set per frame in
    // flight, like the scene color and depth they are written next to): both texture coordinate sets,
    // the world normal and tangent, and the material index with its flags.
    GBuffer0,
    GBuffer1,
    GBuffer2,

    // Guides of the upscaler's denoise step (DLSS ray reconstruction), render sized and owned by the
    // frame manager as well: the diffuse and the specular reflectance of the surface and its shading
    // normal with the roughness in the alpha channel, all written by the deferred shading pass.
    GuideDiffuseAlbedo,
    GuideSpecularAlbedo,
    GuideNormalRoughness,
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

      // Bloom follows the render size through its divisor; the mip count stays fixed.
      const uint32 bloomWidth  = std::max(1u, renderWidth / BLOOM_RESOLUTION_DIVISOR);
      const uint32 bloomHeight = std::max(1u, renderHeight / BLOOM_RESOLUTION_DIVISOR);
      for (const auto instance : {ETextureInstance::BloomDown, ETextureInstance::BloomUp})
      {
        auto& texture = m_textures.at(instance);
        if (texture.width() != bloomWidth || texture.height() != bloomHeight)
          texture.resize(bloomWidth, bloomHeight);
      }

      // The refraction source covers the whole frame: transmissive materials sample it by screen uv.
      auto& sceneColorCopy = m_textures.at(ETextureInstance::SceneColorCopy);
      if (sceneColorCopy.width() != renderWidth || sceneColorCopy.height() != renderHeight)
        sceneColorCopy.resize(renderWidth, renderHeight);

      // The ray tracing debug view follows the render size as well; what it held belongs to the
      // size it was traced at.
      auto& rtDebug = m_textures.at(ETextureInstance::RtDebug);
      if (rtDebug.width() != renderWidth || rtDebug.height() != renderHeight)
        rtDebug.resize(renderWidth, renderHeight);

      // So does the ray traced shadow factor: it is traced at the render size and read back at it.
      auto& rtShadow = m_textures.at(ETextureInstance::RtShadow);
      if (rtShadow.width() != renderWidth || rtShadow.height() != renderHeight)
        rtShadow.resize(renderWidth, renderHeight);

      // The cloud march works in render size through its divisor; the sky background upsamples it.
      // The history it blends against is the same size, and the pass that copies one into the other
      // runs before the sky background reads the result.
      const uint32 cloudsWidth  = std::max(1u, renderWidth / CLOUDS_RESOLUTION_DIVISOR);
      const uint32 cloudsHeight = std::max(1u, renderHeight / CLOUDS_RESOLUTION_DIVISOR);
      for (const auto instance : {ETextureInstance::CloudsColor, ETextureInstance::CloudsHistory})
      {
        auto& texture = m_textures.at(instance);
        if (texture.width() != cloudsWidth || texture.height() != cloudsHeight)
          texture.resize(cloudsWidth, cloudsHeight);
      }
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

      if (instance == ETextureInstance::GBuffer0)
        return m_frameManager.gBufferTexture(frameIndex, 0);

      if (instance == ETextureInstance::GBuffer1)
        return m_frameManager.gBufferTexture(frameIndex, 1);

      if (instance == ETextureInstance::GBuffer2)
        return m_frameManager.gBufferTexture(frameIndex, 2);

      if (instance == ETextureInstance::GuideDiffuseAlbedo)
        return m_frameManager.guideTexture(frameIndex, 0);

      if (instance == ETextureInstance::GuideSpecularAlbedo)
        return m_frameManager.guideTexture(frameIndex, 1);

      if (instance == ETextureInstance::GuideNormalRoughness)
        return m_frameManager.guideTexture(frameIndex, 2);

      auto& texture = m_textures.at(instance);
      const auto index     = texture.handleCount() == 1 ? 0 : frameIndex;
      return texture.handle(index);
    }

    nvrhi::IFramebuffer* sunShadowFramebuffer() const noexcept { return m_sunShadowFramebuffer.Get(); }
    nvrhi::IFramebuffer* localShadowFramebuffer() const noexcept { return m_localShadowFramebuffer.Get(); }

    // (Re)creates the RTXDI textures for the sizes the sampling context reports. Called whenever
    // CRtxdiManager builds its context - the first time the ray traced path runs and again after a
    // render resize, because the PDF layout is tied to the light set and the context.
    void refreshRtxdi(const CRtxdiManager& rtxdi);

    // Creates the volume's textures for the probe grid the manager was sized with: a refresh replaces
    // whatever was there, so a settings change reaches the atlas sizes through here.
    void refreshDdgi(const CDdgiManager& ddgi);

    // The reflection pass writes at half of the given render size: the texture follows it, and the
    // placeholder the manager starts from is replaced the first time a frame renders at a size.
    void refreshRtReflection(uint32 renderWidth, uint32 renderHeight);

    // The occlusion pass writes at half the given render size: the texture follows it, and the
    // placeholder the manager starts from is replaced the first time a frame renders at a size.
    void refreshRtAO(uint32 renderWidth, uint32 renderHeight);
  
  private:
    nvrhi::DeviceHandle m_device;

    // The render size the traced term textures were last built at. The renderer asks for their refresh
    // every frame - the size is only known there, and the check has to be idempotent - so what keeps a
    // steady frame from recreating them lives here.
    uint32 m_rtReflectionWidth  = 0;
    uint32 m_rtReflectionHeight = 0;
    uint32 m_rtAOWidth          = 0;
    uint32 m_rtAOHeight         = 0;

    const dx12::CD3D12FrameManager& m_frameManager;
    FHashFlatMap<ETextureInstance, CTexture> m_textures;
    nvrhi::FramebufferHandle m_sunShadowFramebuffer;
    nvrhi::FramebufferHandle m_localShadowFramebuffer;
  };
}
