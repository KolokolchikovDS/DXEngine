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

  // The meshlet depth pixel shader always exports a color target, so the shadow
  // framebuffer carries a dummy one; color writes stay masked like in CullingDepth.
  auto sunShadowDummyDesc = nvrhi::TextureDesc{};
  sunShadowDummyDesc.width            = SHADOW_MAP_SIZE;
  sunShadowDummyDesc.height           = SHADOW_MAP_SIZE;
  sunShadowDummyDesc.format           = nvrhi::Format::R8_UNORM;
  sunShadowDummyDesc.debugName        = "SunShadowDummy";
  sunShadowDummyDesc.isRenderTarget   = true;
  sunShadowDummyDesc.isUAV            = false;
  sunShadowDummyDesc.clearValue       = nvrhi::Color(0.0f);
  sunShadowDummyDesc.initialState     = nvrhi::ResourceStates::RenderTarget;
  sunShadowDummyDesc.keepInitialState = true;
  textureInserter(ETextureInstance::SunShadowDummy, textureCreator(sunShadowDummyDesc));

  auto sunShadowFramebufferDesc = nvrhi::FramebufferDesc{}
                                      .addColorAttachment(m_textures.at(ETextureInstance::SunShadowDummy).handle(0))
                                      .setDepthAttachment(m_textures.at(ETextureInstance::SunShadowMap).handle(0));
  m_sunShadowFramebuffer        = m_device->createFramebuffer(sunShadowFramebufferDesc);
  CHECK_MSG(m_sunShadowFramebuffer, "Failed to create sun shadow framebuffer")
}
