module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
#include <algorithm>
#include <utility>
#include <string>
export module Engine.Graphics.Texture;

import Engine.Foundation.CoreTypes;


export namespace gfx
{

  nvrhi::TextureDesc renderTargetMsaaDesc(int32 width, int32 height, uint32 sampleCount, nvrhi::Format format, FString debugName)
  {
    nvrhi::TextureDesc desc;
    desc.dimension      = nvrhi::TextureDimension::Texture2DMS;
    desc.width          = static_cast<uint32>(width);
    desc.height         = static_cast<uint32>(height);
    desc.sampleCount    = sampleCount;
    desc.sampleQuality  = 0;
    desc.mipLevels      = 1;
    desc.format         = format;
    desc.debugName      = std::move(debugName);
    desc.isRenderTarget = true;
    desc.isUAV          = false;
    desc.clearValue     = nvrhi::Color(0.f);
    desc.enableAutomaticStateTracking(nvrhi::ResourceStates::RenderTarget);
    
    return desc;
  }


  
  nvrhi::TextureHandle createTexture(nvrhi::IDevice* device, const nvrhi::TextureDesc& desc)
  {
    return device->createTexture(desc);
  }

  class CTexture
  {
  public:
    explicit CTexture(nvrhi::IDevice* device, const nvrhi::TextureDesc& desc, size_t numTextures = 1)
      : m_device{device},
        m_desc{desc}
    {
      CHECK_MSG(numTextures > 0, "Count of textures must be greater than 0")
      m_handles.reserve(numTextures);
      createHandles(numTextures);
    }

    nvrhi::TextureHandle handle(size_t index = 0) const noexcept { return m_handles.at(index); }
    size_t handleCount() const noexcept { return m_handles.size(); }

    void resize(uint32 width, uint32 height)
    {
      m_desc.width  = width;
      m_desc.height = height;
      const auto textureCount  = m_handles.size();
      m_handles.clear();
      createHandles(textureCount);
    }
    
    const nvrhi::TextureDesc& params() const noexcept { return m_desc; }
    uint32 width() const noexcept { return m_desc.width; }
    uint32 height() const noexcept { return m_desc.height; }
    uint32 mipLevels() const noexcept { return m_desc.mipLevels; }
    nvrhi::Format format() const noexcept { return m_desc.format; }

  private:
    void createHandles(size_t numTextures)
    {
      for (size_t index = 0; index < numTextures; ++index)
      {
        auto handle = createTexture(m_device, m_desc);
        CHECK_MSG(handle, "Failed to create texture: " + m_desc.debugName)
        m_handles.push_back(handle);
      }
    }

    nvrhi::IDevice* m_device  = nullptr;
    nvrhi::TextureDesc m_desc = {};
    FVector<nvrhi::TextureHandle> m_handles;
  };
}