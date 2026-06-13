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

  
}