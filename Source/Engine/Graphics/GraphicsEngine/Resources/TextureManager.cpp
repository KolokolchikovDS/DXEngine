module;
#include <nvrhi/nvrhi.h>
#include "Shared/SharedRenderTypes.h"
#include <Core/CheckMacros.h>
module Engine.Graphics.TextureManager;


namespace
{
  void tryEmplaceTexture(FHashFlatMap<gfx::ETextureInstance, gfx::CTexture>& textures, gfx::ETextureInstance key, gfx::CTexture texture)
  {
    auto [_, result] = textures.try_emplace(key, std::move(texture));
    CHECK_MSG(result, "Texture key has already been added")
  }
}

gfx::CTextureManager::CTextureManager(nvrhi::DeviceHandle device, const dx12::CD3D12FrameManager& frameManager)
  : m_device{device},
    m_frameManager{frameManager}
{
  auto textureInserter = [this](ETextureInstance key, gfx::CTexture texture)
  {
    tryEmplaceTexture(m_textures, key, std::move(texture));
  };

  auto textureCreator = [this](const nvrhi::TextureDesc& desc, size_t numTextures = 1)
  {
    return CTexture(m_device, desc, numTextures);
  };

  const auto& window = m_frameManager.currentFrameBufferDimensions();

  const auto msaaTextTextureDesc = renderTargetMsaaDesc(window.width, window.height, 4, nvrhi::Format::SRGBA8_UNORM, "Text MSAA Target");
  textureInserter(ETextureInstance::ScreenSpaceTextMsaa, textureCreator(msaaTextTextureDesc));

  auto textResolveTextureDesc = msaaTextTextureDesc;
  textResolveTextureDesc.dimension          = nvrhi::TextureDimension::Texture2D;
  textResolveTextureDesc.sampleCount        = 1;
  textResolveTextureDesc.debugName          = "Render Text Texture (Resolved)";
  textResolveTextureDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::ShaderResource);
  textureInserter(ETextureInstance::ScreenSpaceTextResolveTexture, textureCreator(textResolveTextureDesc));

  // Previous frame's SSAO, sampled by the scene draws. Display-sized to cover any
  // render size (sampling is uv-relative); first/resized frame reads stale data.
  auto ssaoHistoryDesc = nvrhi::TextureDesc{};
  ssaoHistoryDesc.width            = static_cast<uint32>(window.width);
  ssaoHistoryDesc.height           = static_cast<uint32>(window.height);
  // R16_UNORM: AO values live in a narrow 0.85-1.0 band; 8-bit quantization
  // shows as horizontal banding on smooth gradients (floor).
  ssaoHistoryDesc.format           = nvrhi::Format::R16_UNORM;
  ssaoHistoryDesc.debugName        = "SsaoHistory";
  ssaoHistoryDesc.isRenderTarget   = false;
  ssaoHistoryDesc.isUAV            = true;
  ssaoHistoryDesc.clearValue       = nvrhi::Color(1.0f, 0.0f, 0.0f, 0.0f);
  ssaoHistoryDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  ssaoHistoryDesc.keepInitialState = true;
  textureInserter(ETextureInstance::SsaoHistory, textureCreator(ssaoHistoryDesc));

  // XeGTAO working set (render-sized, see resizeRenderTextures). The depth
  // pyramid carries 5 mips addressed individually by the prefilter pass.
  auto xegtaoDepthDesc = nvrhi::TextureDesc{};
  xegtaoDepthDesc.width            = static_cast<uint32>(window.width);
  xegtaoDepthDesc.height           = static_cast<uint32>(window.height);
  xegtaoDepthDesc.mipLevels        = 5;
  xegtaoDepthDesc.format           = nvrhi::Format::R16_FLOAT;
  xegtaoDepthDesc.debugName        = "XegtaoDepth";
  xegtaoDepthDesc.isRenderTarget   = false;
  xegtaoDepthDesc.isUAV            = true;
  xegtaoDepthDesc.clearValue       = nvrhi::Color(0.0f);
  xegtaoDepthDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  xegtaoDepthDesc.keepInitialState = true;
  textureInserter(ETextureInstance::XegtaoDepth, textureCreator(xegtaoDepthDesc));

  auto makeXegtaoFlatDesc = [&](ETextureInstance instance, const char* name, nvrhi::Format format)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = static_cast<uint32>(window.width);
    desc.height           = static_cast<uint32>(window.height);
    desc.format           = format;
    desc.debugName        = name;
    desc.isRenderTarget   = false;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    textureInserter(instance, textureCreator(desc));
  };
  // Packed AO terms (uint = visibility * 1.5 * 255, no bent normals).
  makeXegtaoFlatDesc(ETextureInstance::XegtaoAO, "XegtaoAO", nvrhi::Format::R8_UINT);
  makeXegtaoFlatDesc(ETextureInstance::XegtaoAOPong, "XegtaoAOPong", nvrhi::Format::R8_UINT);
  // Packed depth edges for the denoiser.
  makeXegtaoFlatDesc(ETextureInstance::XegtaoEdges, "XegtaoEdges", nvrhi::Format::R8_UNORM);

  // FidelityFX-CACAO working set (derived sizes, see resizeRenderTextures).
  // Deinterleaved layers are Texture2DArray views addressed per slice.
  const auto cacaoQuarterWidth  = (static_cast<uint32>(window.width) + 3) / 4;
  const auto cacaoQuarterHeight = (static_cast<uint32>(window.height) + 3) / 4;
  auto makeCacaoDesc = [&](ETextureInstance instance, const char* name, nvrhi::Format format, uint32 width, uint32 height,
                           uint32 arraySize, uint32 mipLevels)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = width;
    desc.height           = height;
    desc.arraySize        = arraySize;
    desc.mipLevels        = mipLevels;
    desc.format           = format;
    desc.debugName        = name;
    desc.isRenderTarget   = false;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    textureInserter(instance, textureCreator(desc));
  };
  makeCacaoDesc(ETextureInstance::CacaoDepth, "CacaoDepth", nvrhi::Format::R16_FLOAT, cacaoQuarterWidth, cacaoQuarterHeight, 4, 4);
  makeCacaoDesc(ETextureInstance::CacaoNormals, "CacaoNormals", nvrhi::Format::RGBA8_SNORM, cacaoQuarterWidth, cacaoQuarterHeight, 4, 1);
  makeCacaoDesc(ETextureInstance::CacaoAOPing, "CacaoAOPing", nvrhi::Format::RG8_UNORM, cacaoQuarterWidth, cacaoQuarterHeight, 4, 1);
  makeCacaoDesc(ETextureInstance::CacaoAOPong, "CacaoAOPong", nvrhi::Format::RG8_UNORM, cacaoQuarterWidth, cacaoQuarterHeight, 4, 1);
  makeCacaoDesc(
      ETextureInstance::CacaoImportance, "CacaoImportance", nvrhi::Format::R8_UNORM, (cacaoQuarterWidth + 1) / 2,
      (cacaoQuarterHeight + 1) / 2, 1, 1);
  makeCacaoDesc(ETextureInstance::CacaoLoadCounter, "CacaoLoadCounter", nvrhi::Format::R32_UINT, 1, 1, 1, 1);

  auto sunShadowDesc = nvrhi::TextureDesc{};
  sunShadowDesc.width            = SHADOW_MAP_SIZE;
  sunShadowDesc.height           = SHADOW_MAP_SIZE;
  sunShadowDesc.format           = nvrhi::Format::D32;
  sunShadowDesc.debugName        = "SunShadowMap";
  sunShadowDesc.isRenderTarget   = true;
  sunShadowDesc.isUAV            = false;
  sunShadowDesc.clearValue       = nvrhi::Color(1.0f, 0.0f, 0.0f, 0.0f);
  sunShadowDesc.initialState     = nvrhi::ResourceStates::DepthWrite;
  sunShadowDesc.keepInitialState = true;
  textureInserter(ETextureInstance::SunShadowMap, textureCreator(sunShadowDesc));

  // The meshlet depth pixel shader exports color + motion, so the shadow
  // framebuffer carries dummy targets; color writes stay masked like in CullingDepth.
  auto makeShadowDummyDesc = [](const char* name, uint32 size)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = size;
    desc.height           = size;
    desc.format           = nvrhi::Format::R8_UNORM;
    desc.debugName        = name;
    desc.isRenderTarget   = true;
    desc.isUAV            = false;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::RenderTarget;
    desc.keepInitialState = true;
    return desc;
  };
  textureInserter(ETextureInstance::SunShadowDummy0, textureCreator(makeShadowDummyDesc("SunShadowDummy0", SHADOW_MAP_SIZE)));
  textureInserter(ETextureInstance::SunShadowDummy1, textureCreator(makeShadowDummyDesc("SunShadowDummy1", SHADOW_MAP_SIZE)));

  auto sunShadowFramebufferDesc = nvrhi::FramebufferDesc{}
                                      .addColorAttachment(m_textures.at(ETextureInstance::SunShadowDummy0).handle(0))
                                      .addColorAttachment(m_textures.at(ETextureInstance::SunShadowDummy1).handle(0))
                                      .setDepthAttachment(m_textures.at(ETextureInstance::SunShadowMap).handle(0));
  m_sunShadowFramebuffer        = m_device->createFramebuffer(sunShadowFramebufferDesc);
  CHECK_MSG(m_sunShadowFramebuffer, "Failed to create sun shadow framebuffer")

  auto localShadowDesc = nvrhi::TextureDesc{};
  localShadowDesc.width            = LOCAL_SHADOW_ATLAS_SIZE;
  localShadowDesc.height           = LOCAL_SHADOW_ATLAS_SIZE;
  localShadowDesc.format           = nvrhi::Format::D32;
  localShadowDesc.debugName        = "LocalShadowAtlas";
  localShadowDesc.isRenderTarget   = true;
  localShadowDesc.isUAV            = false;
  localShadowDesc.clearValue       = nvrhi::Color(1.0f, 0.0f, 0.0f, 0.0f);
  localShadowDesc.initialState     = nvrhi::ResourceStates::DepthWrite;
  localShadowDesc.keepInitialState = true;
  textureInserter(ETextureInstance::LocalShadowAtlas, textureCreator(localShadowDesc));

  // Both depth pixel shaders export color + motion, so the atlas framebuffer
  // carries two dummy targets; writes stay masked.
  textureInserter(ETextureInstance::LocalShadowDummy0, textureCreator(makeShadowDummyDesc("LocalShadowDummy0", LOCAL_SHADOW_ATLAS_SIZE)));
  textureInserter(ETextureInstance::LocalShadowDummy1, textureCreator(makeShadowDummyDesc("LocalShadowDummy1", LOCAL_SHADOW_ATLAS_SIZE)));

  auto localShadowFramebufferDesc = nvrhi::FramebufferDesc{}
                                        .addColorAttachment(m_textures.at(ETextureInstance::LocalShadowDummy0).handle(0))
                                        .addColorAttachment(m_textures.at(ETextureInstance::LocalShadowDummy1).handle(0))
                                        .setDepthAttachment(m_textures.at(ETextureInstance::LocalShadowAtlas).handle(0));
  m_localShadowFramebuffer        = m_device->createFramebuffer(localShadowFramebufferDesc);
  CHECK_MSG(m_localShadowFramebuffer, "Failed to create local shadow framebuffer")
}
