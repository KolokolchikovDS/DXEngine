module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.Texture;

import Engine.Foundation.CoreTypes;

import <algorithm>;
import <utility>;


export namespace gfx
{
  struct TextureParams
  {
    uint32 width                      = 1;
    uint32 height                     = 1;
    uint32 depth                      = 1;
    uint32 mipLevels                  = 1;
    uint32 arraySize                  = 1;
    uint32 sampleCount                = 1;
    nvrhi::Format format              = nvrhi::Format::RGBA8_UNORM;
    nvrhi::TextureDimension dimension = nvrhi::TextureDimension::Texture2D;
    bool isRenderTarget               = false;
    bool isDepthStencil               = false;
    bool isUAV                        = false;
    bool isTypeless                   = false;
    nvrhi::Color clearValue           = nvrhi::Color(0.f);
  };

  TextureParams colorTarget(uint32 width, uint32 height, nvrhi::Format fmt = nvrhi::Format::RGBA8_UNORM, uint32 samples = 1)
  {
    TextureParams params;
    params.width          = width;
    params.height         = height;
    params.format         = fmt;
    params.sampleCount    = samples;
    params.dimension      = samples > 1 ? nvrhi::TextureDimension::Texture2DMS : nvrhi::TextureDimension::Texture2D;
    params.isRenderTarget = true;
    return params;
  }

  TextureParams depthTarget(uint32 width, uint32 height, nvrhi::Format fmt = nvrhi::Format::D32, uint32 samples = 1)
  {
    TextureParams params;
    params.width          = width;
    params.height         = height;
    params.format         = fmt;
    params.sampleCount    = samples;
    params.dimension      = samples > 1 ? nvrhi::TextureDimension::Texture2DMS : nvrhi::TextureDimension::Texture2D;
    params.isRenderTarget = true;
    params.isDepthStencil = true;
    params.clearValue     = nvrhi::Color(0.f); // far-plane = 0 for reversed-Z
    return params;
  }

  TextureParams storageTexture(uint32 width, uint32 height, nvrhi::Format fmt = nvrhi::Format::RGBA16_FLOAT)
  {
    TextureParams params;
    params.width  = width;
    params.height = height;
    params.format = fmt;
    params.isUAV  = true;
    return params;
  }

  TextureParams sampled2D(uint32 width, uint32 height, nvrhi::Format fmt = nvrhi::Format::RGBA8_UNORM, uint32 mips = 1)
  {
    TextureParams params;
    params.width     = width;
    params.height    = height;
    params.format    = fmt;
    params.mipLevels = mips;
    return params;
  }

  TextureParams sampledCube(uint32 size, nvrhi::Format fmt = nvrhi::Format::RGBA16_FLOAT, uint32 mips = 1)
  {
    TextureParams params;
    params.width     = size;
    params.height    = size;
    params.arraySize = 6;
    params.format    = fmt;
    params.mipLevels = mips;
    params.dimension = nvrhi::TextureDimension::TextureCube;
    return params;
  }
  
  nvrhi::TextureHandle createTexture(nvrhi::IDevice* device, const TextureParams& params, const FString& debugName)
  {
    nvrhi::TextureDesc desc;
    desc.width          = params.width;
    desc.height         = params.height;
    desc.depth          = params.depth;
    desc.mipLevels      = params.mipLevels;
    desc.arraySize      = params.arraySize;
    desc.sampleCount    = params.sampleCount;
    desc.format         = params.format;
    desc.dimension      = params.dimension;
    desc.isRenderTarget = params.isRenderTarget;
    desc.isUAV          = params.isUAV;
    desc.isTypeless     = params.isTypeless;
    desc.debugName      = debugName;

    if (params.isRenderTarget || params.isDepthStencil)
    {
      desc.useClearValue = true;
      desc.clearValue    = params.clearValue;
    }

    if (params.isDepthStencil)
      desc.enableAutomaticStateTracking(nvrhi::ResourceStates::DepthWrite);
    else if (params.isRenderTarget)
      desc.enableAutomaticStateTracking(nvrhi::ResourceStates::RenderTarget);
    else if (params.isUAV)
      desc.enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess);
    else
      desc.enableAutomaticStateTracking(nvrhi::ResourceStates::ShaderResource);

    return device->createTexture(desc);
  }

  void writeTextureData(
      nvrhi::CommandListHandle cmdList,
      nvrhi::TextureHandle texture,
      const TextureParams& params,
      const void* data,
      uint32 mipLevel,
      uint32 arraySlice)
  {
    if (!data)
      return;

    const uint32 mipWidth   = std::max(1u, params.width >> mipLevel);
    const auto bytesPerBlock = nvrhi::getFormatInfo(params.format).bytesPerBlock;
    const auto rowPitch      = mipWidth * bytesPerBlock;

    cmdList->writeTexture(texture, arraySlice, mipLevel, data, rowPitch);
  }
  
  class CTexture
  {
  public:
    explicit CTexture(nvrhi::IDevice* device, const TextureParams& params, const FString& debugName, size_t numTextures = 1)
      : m_device{device},
        m_params{params},
        m_debugName{debugName}
    {
      CHECK_MSG(numTextures > 0, "Count of textures must be greater than 0")
      m_handles.reserve(numTextures);
      createHandles(numTextures);
    }
    
    nvrhi::TextureHandle handle(size_t index = 0) const noexcept { return m_handles[index]; }
    nvrhi::TextureHandle readHandle() const noexcept { return m_handles[m_readIndex]; }
    nvrhi::TextureHandle writeHandle() const noexcept { return m_handles[1 - m_readIndex]; }
    
    void swap() noexcept { m_readIndex = 1 - m_readIndex; }

    size_t count() const noexcept { return m_handles.size(); }

    void resize(uint32 width, uint32 height)
    {
      m_params.width  = width;
      m_params.height = height;
      const auto n    = m_handles.size();
      m_handles.clear();
      createHandles(n);
    }

    void uploadData(nvrhi::CommandListHandle cmdList, const void* data, uint32 mipLevel = 0, uint32 arraySlice = 0, size_t index = 0)
    {
      writeTextureData(cmdList, m_handles[index], m_params, data, mipLevel, arraySlice);
    }

    const TextureParams& params() const noexcept { return m_params; }
    uint32 width() const noexcept { return m_params.width; }
    uint32 height() const noexcept { return m_params.height; }
    nvrhi::Format format() const noexcept { return m_params.format; }

    bool operator==(const CTexture& other) const { return m_handles == other.m_handles; }
    explicit operator bool() const noexcept { return !m_handles.empty() && m_handles[0] != nullptr; }

  private:
    void createHandles(size_t numTextures)
    {
      for (size_t i = 0; i < numTextures; ++i)
      {
        const auto name = numTextures == 1 ? m_debugName : m_debugName + FString(std::to_string(i).c_str());
        auto handle     = createTexture(m_device, m_params, name);
        CHECK_MSG(handle, "Failed to create texture: " + name)
        m_handles.push_back(handle);
      }
    }

    nvrhi::IDevice* m_device = nullptr;
    TextureParams m_params   = {};
    FString m_debugName      = {};
    FVector<nvrhi::TextureHandle> m_handles;
    size_t m_readIndex = 0;
  };
}