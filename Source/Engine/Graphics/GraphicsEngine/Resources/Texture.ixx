module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.Texture;

import Engine.Graphics.Utils;
import Engine.Foundation.CoreTypes;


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

  class CTexture
  {
  public:
    CTexture() = default;

    explicit CTexture(nvrhi::IDevice* device, const TextureParams& params, const FString& debugName)
      : m_params{params},
        m_debugName{debugName}
    {
      m_handle = createFromParams(device);
      CHECK_MSG(m_handle, "Failed to create texture: " + debugName)
    }

    void resize(nvrhi::IDevice* device, uint32 width, uint32 height)
    {
      m_params.width  = width;
      m_params.height = height;
      m_handle        = createFromParams(device);
      CHECK_MSG(m_handle, "Failed to recreate texture: " + m_debugName)
    }

    void uploadData(nvrhi::CommandListHandle cmdList, const void* data, size_t dataSize, uint32 mipLevel = 0, uint32 arraySlice = 0)
    {
      if (!data || dataSize == 0)
        return;

      const uint32 mipWidth  = std::max(1u, m_params.width >> mipLevel);
      const uint32 mipHeight = std::max(1u, m_params.height >> mipLevel);

      const auto bytesPerPixel = nvrhi::getFormatInfo(m_params.format).bytesPerBlock;
      const auto rowPitch      = mipWidth * bytesPerPixel;

      cmdList->writeTexture(m_handle, arraySlice, mipLevel, data, rowPitch);
    }

    nvrhi::TextureHandle handle() const noexcept { return m_handle; }
    const TextureParams& params() const noexcept { return m_params; }
    uint32 width() const noexcept { return m_params.width; }
    uint32 height() const noexcept { return m_params.height; }
    nvrhi::Format format() const noexcept { return m_params.format; }

    bool operator==(const CTexture& other) const { return m_handle == other.m_handle; }
    explicit operator bool() const noexcept { return m_handle != nullptr; }

  private:
    nvrhi::TextureHandle createFromParams(nvrhi::IDevice* device) const
    {
      nvrhi::TextureDesc desc;
      desc.width          = m_params.width;
      desc.height         = m_params.height;
      desc.depth          = m_params.depth;
      desc.mipLevels      = m_params.mipLevels;
      desc.arraySize      = m_params.arraySize;
      desc.sampleCount    = m_params.sampleCount;
      desc.format         = m_params.format;
      desc.dimension      = m_params.dimension;
      desc.isRenderTarget = m_params.isRenderTarget;
      desc.isUAV          = m_params.isUAV;
      desc.isTypeless     = m_params.isTypeless;
      desc.debugName      = m_debugName;

      if (m_params.isRenderTarget || m_params.isDepthStencil)
      {
        desc.useClearValue = true;
        desc.clearValue    = m_params.clearValue;
      }

      if (m_params.isDepthStencil)
        desc.enableAutomaticStateTracking(nvrhi::ResourceStates::DepthWrite);
      else if (m_params.isRenderTarget)
        desc.enableAutomaticStateTracking(nvrhi::ResourceStates::RenderTarget);
      else if (m_params.isUAV)
        desc.enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess);
      else
        desc.enableAutomaticStateTracking(nvrhi::ResourceStates::ShaderResource);

      return device->createTexture(desc);
    }

    TextureParams m_params        = {};
    FString m_debugName           = {};
    nvrhi::TextureHandle m_handle = nullptr;
  };
}