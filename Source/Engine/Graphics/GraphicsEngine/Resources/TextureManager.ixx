module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.TextureManager;

import Engine.Graphics.Texture;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export enum class ETextureInstance
  {
    Undefined,
    
    ScreenSpaceTextMsaa,
    ScreenSpaceTextResolveTexture,
  };

  export class CTextureManager
  {
  public:
    CTextureManager(nvrhi::DeviceHandle, const dx12::CD3D12FrameManager&);

    const CTexture& texture(ETextureInstance instance) const { return m_textures.at(instance); }
    CTexture& texture(ETextureInstance instance) { return m_textures.at(instance); }

    nvrhi::TextureHandle handle(ETextureInstance instance, size_t frameIndex) const
    {
      auto& texture = m_textures.at(instance);
      const auto index     = texture.handleCount() == 1 ? 0 : frameIndex;
      return texture.handle(index);
    }
  
  private:
    nvrhi::DeviceHandle m_device;
    const dx12::CD3D12FrameManager& m_frameManager;
    FHashFlatMap<ETextureInstance, CTexture> m_textures;
  };
}