module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.TextureManager;

import Engine.Graphics.Texture;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export enum class ETextureInstance
  {
  };

  export class CTextureManager
  {
  public:
    explicit CTextureManager(nvrhi::DeviceHandle);

    const CTexture& buffer(ETextureInstance texture) const { return m_textures.at(texture); }
    CTexture& buffer(ETextureInstance texture) { return m_textures.at(texture); }

    nvrhi::BufferHandle handle(ETextureInstance, size_t frameIndex) const;
    
  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<ETextureInstance, CTexture> m_textures;
  };
}