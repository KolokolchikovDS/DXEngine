module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.Texture;

import Engine.Foundation.CoreTypes;

import <algorithm>;
import <utility>;
import <string>;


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
  
  uint32 maxMipLevels(uint32 width, uint32 height)
  {
    uint32 levels = 1;
    uint32 size   = std::max(width, height);
    while (size > 1)
    {
      size >>= 1;
      ++levels;
    }
    return levels;
  }

  struct MipFootprint
  {
    uint32 width;     // texels at this mip
    uint32 height;    // texels at this mip
    uint32 rowPitch;  // bytes per row of blocks
    size_t sliceSize; // bytes for the whole 2D slice at this mip
  };

  MipFootprint mipFootprint(const TextureParams& params, uint32 mipLevel)
  {
    const auto info        = nvrhi::getFormatInfo(params.format);
    const uint32 blockSize = std::max<uint32>(1u, info.blockSize); // 1 uncompressed, 4 for BC

    const uint32 mipWidth  = std::max(1u, params.width  >> mipLevel);
    const uint32 mipHeight = std::max(1u, params.height >> mipLevel);

    const uint32 blocksX = (mipWidth  + blockSize - 1) / blockSize;
    const uint32 blocksY = (mipHeight + blockSize - 1) / blockSize;

    const uint32 rowPitch  = blocksX * info.bytesPerBlock;
    const size_t sliceSize = static_cast<size_t>(rowPitch) * blocksY;

    return MipFootprint{mipWidth, mipHeight, rowPitch, sliceSize};
  }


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
  
  TextureParams sampledMipped(uint32 width, uint32 height, nvrhi::Format fmt = nvrhi::Format::RGBA8_UNORM, uint32 mips = 0)
  {
    TextureParams params;
    params.width     = width;
    params.height    = height;
    params.format    = fmt;
    params.mipLevels = mips == 0 ? maxMipLevels(width, height) : mips;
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

    const auto fp = mipFootprint(params, mipLevel);
    cmdList->writeTexture(texture, arraySlice, mipLevel, data, fp.rowPitch);
  }
  
  inline void writeMipChain(
      nvrhi::CommandListHandle cmdList,
      nvrhi::TextureHandle texture,
      const TextureParams& params,
      const void* data,
      size_t dataSize,
      uint32 arraySlice = 0)
  {
    if (!data || dataSize == 0)
      return;

    const auto* bytes = static_cast<const uint8*>(data);
    size_t offset     = 0;

    for (uint32 mip = 0; mip < params.mipLevels; ++mip)
    {
      const auto fp = mipFootprint(params, mip);
      if (offset + fp.sliceSize > dataSize)
        break; // guard against truncated / mip0-only source data

      cmdList->writeTexture(texture, arraySlice, mip, bytes + offset, fp.rowPitch);
      offset += fp.sliceSize;
    }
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
    
    void uploadMipChain(nvrhi::CommandListHandle cmdList, const void* data, size_t dataSize, uint32 arraySlice = 0, size_t index = 0)
    {
      writeMipChain(cmdList, m_handles[index], m_params, data, dataSize, arraySlice);
    }

    const TextureParams& params() const noexcept { return m_params; }
    uint32 width() const noexcept { return m_params.width; }
    uint32 height() const noexcept { return m_params.height; }
    uint32 mipLevels() const noexcept { return m_params.mipLevels; }
    nvrhi::Format format() const noexcept { return m_params.format; }

    bool operator==(const CTexture& other) const { return m_handles == other.m_handles; }
    explicit operator bool() const noexcept { return !m_handles.empty() && m_handles[0] != nullptr; }

  private:
    void createHandles(size_t numTextures)
    {
      for (size_t i = 0; i < numTextures; ++i)
      {
        const auto name = numTextures == 1 ? m_debugName : m_debugName +  FString(std::to_string(i));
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
