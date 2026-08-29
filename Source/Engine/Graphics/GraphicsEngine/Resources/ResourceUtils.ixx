module;
#include <nvrhi/nvrhi.h>
#include <dxgiformat.h>
#include <algorithm>
export module Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

export namespace gfx
{
  size_t textureMemoryBytes(const nvrhi::TextureDesc& desc)
  {
    const auto& fmtInfo = nvrhi::getFormatInfo(desc.format);
    uint64 total        = 0;

    for (uint32 mip = 0; mip < desc.mipLevels; ++mip)
    {
      const uint32 mipWidth  = std::max(desc.width >> mip, 1u);
      const uint32 mipHeight = std::max(desc.height >> mip, 1u);
      const uint32 blocksX   = (mipWidth + fmtInfo.blockSize - 1) / fmtInfo.blockSize;
      const uint32 blocksY   = (mipHeight + fmtInfo.blockSize - 1) / fmtInfo.blockSize;
      total += static_cast<uint64>(blocksX) * blocksY * fmtInfo.bytesPerBlock;
    }

    return static_cast<size_t>(total * desc.arraySize);
  }

  nvrhi::Format dxgiFormatToNvrhiFormat(uint32 dxgiFormat)
  {
    switch (static_cast<DXGI_FORMAT>(dxgiFormat))
    {
      case DXGI_FORMAT_R8G8B8A8_UNORM: return nvrhi::Format::RGBA8_UNORM;
      case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return nvrhi::Format::SRGBA8_UNORM;
      case DXGI_FORMAT_B8G8R8A8_UNORM: return nvrhi::Format::BGRA8_UNORM;
      case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return nvrhi::Format::SBGRA8_UNORM;
      case DXGI_FORMAT_B8G8R8X8_UNORM: return nvrhi::Format::BGRX8_UNORM;
      case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB: return nvrhi::Format::SBGRX8_UNORM;
      case DXGI_FORMAT_R8_UNORM: return nvrhi::Format::R8_UNORM;
      case DXGI_FORMAT_R8_SNORM: return nvrhi::Format::R8_SNORM;
      case DXGI_FORMAT_R16_UNORM: return nvrhi::Format::R16_UNORM;
      case DXGI_FORMAT_R16G16_FLOAT: return nvrhi::Format::RG16_FLOAT;
      case DXGI_FORMAT_R16G16B16A16_FLOAT: return nvrhi::Format::RGBA16_FLOAT;
      case DXGI_FORMAT_R32_FLOAT: return nvrhi::Format::R32_FLOAT;
      case DXGI_FORMAT_R32G32_FLOAT: return nvrhi::Format::RG32_FLOAT;
      case DXGI_FORMAT_R32G32B32A32_FLOAT: return nvrhi::Format::RGBA32_FLOAT;
      case DXGI_FORMAT_R10G10B10A2_UNORM: return nvrhi::Format::R10G10B10A2_UNORM;
      case DXGI_FORMAT_R11G11B10_FLOAT: return nvrhi::Format::R11G11B10_FLOAT;
      case DXGI_FORMAT_BC1_UNORM: return nvrhi::Format::BC1_UNORM;
      case DXGI_FORMAT_BC1_UNORM_SRGB: return nvrhi::Format::BC1_UNORM_SRGB;
      case DXGI_FORMAT_BC2_UNORM: return nvrhi::Format::BC2_UNORM;
      case DXGI_FORMAT_BC2_UNORM_SRGB: return nvrhi::Format::BC2_UNORM_SRGB;
      case DXGI_FORMAT_BC3_UNORM: return nvrhi::Format::BC3_UNORM;
      case DXGI_FORMAT_BC3_UNORM_SRGB: return nvrhi::Format::BC3_UNORM_SRGB;
      case DXGI_FORMAT_BC4_UNORM: return nvrhi::Format::BC4_UNORM;
      case DXGI_FORMAT_BC4_SNORM: return nvrhi::Format::BC4_SNORM;
      case DXGI_FORMAT_BC5_UNORM: return nvrhi::Format::BC5_UNORM;
      case DXGI_FORMAT_BC5_SNORM: return nvrhi::Format::BC5_SNORM;
      case DXGI_FORMAT_BC7_UNORM: return nvrhi::Format::BC7_UNORM;
      case DXGI_FORMAT_BC7_UNORM_SRGB: return nvrhi::Format::BC7_UNORM_SRGB;
      default: return nvrhi::Format::UNKNOWN;
    }
  }

  bool checkShaderHandle(nvrhi::ShaderHandle handle, const FString& shaderName)
  {
    if (handle)
    {
      logInfo("Created shader with name: ", shaderName);
      return true;
    }
    logError("Failed to create shader with name: ", shaderName);
    return false;
  }

  nvrhi::BufferHandle createUploadBuffer(nvrhi::DeviceHandle device, size_t countTypes, size_t typeSize, const FString& debugName)
  {
    nvrhi::BufferDesc uploadDesc;
    uploadDesc.byteSize     = typeSize * countTypes;
    uploadDesc.structStride = static_cast<uint32>(typeSize);
    uploadDesc.debugName    = debugName;
    uploadDesc.cpuAccess    = nvrhi::CpuAccessMode::Write;
    uploadDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopySource);
    return device->createBuffer(uploadDesc);
  }

  nvrhi::BufferHandle createStructuredBuffer(
      nvrhi::DeviceHandle device,
      size_t countTypes,
      size_t typeSize,
      const FString& debugName,
      bool haveUAVs,
      bool isDrawIndirectArgs)
  {
    nvrhi::BufferDesc desc;
    desc.byteSize     = typeSize * countTypes;
    desc.structStride = static_cast<uint32>(typeSize);
    desc.debugName    = debugName;
    desc.cpuAccess    = nvrhi::CpuAccessMode::None;
    desc.enableAutomaticStateTracking(haveUAVs ? nvrhi::ResourceStates::UnorderedAccess : nvrhi::ResourceStates::CopyDest);
    desc.canHaveUAVs = haveUAVs;
    desc.isDrawIndirectArgs = isDrawIndirectArgs;
    return device->createBuffer(desc);
  }

  nvrhi::BufferHandle createRawBuffer(
      nvrhi::DeviceHandle device,
      size_t countTypes,
      size_t typeSize,
      const FString& debugName,
      bool haveUAVs)
  {
    auto desc = nvrhi::BufferDesc{}
                .setCanHaveRawViews(true)
                .setByteSize(typeSize * countTypes)
                .enableAutomaticStateTracking(haveUAVs ? nvrhi::ResourceStates::UnorderedAccess : nvrhi::ResourceStates::CopyDest)
                .setDebugName(debugName.data()).setCanHaveUAVs(haveUAVs);
    return device->createBuffer(desc);
  }

  nvrhi::BufferHandle createVolatileConstantBuffer(nvrhi::DeviceHandle device, size_t countTypes, size_t typeSize, const FString& debugName)
  {
    auto constantBufferDesc = nvrhi::BufferDesc()
                              .setByteSize(typeSize * countTypes)
                              .setIsConstantBuffer(true)
                              .setIsVolatile(true)
                              .setDebugName(debugName.data())
                              .enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);

    return device->createBuffer(constantBufferDesc);
  }

  nvrhi::BufferHandle createConstantBuffer(nvrhi::DeviceHandle device, size_t size, const FString& debugName)
  {
    auto constantBufferDesc = nvrhi::BufferDesc()
                              .setByteSize(size)
                              .setIsConstantBuffer(true)
                              .setDebugName(debugName.data())
                              .enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);

    return device->createBuffer(constantBufferDesc);
  }

  void updateGpuBuffer(
      nvrhi::DeviceHandle device,
      nvrhi::CommandListHandle commandList,
      nvrhi::BufferHandle uploadBuffer,
      nvrhi::BufferHandle gpuBuffer,
      const void* data,
      size_t size,
      size_t typeSize)
  {
    auto pMappedBuf = device->mapBuffer(uploadBuffer, nvrhi::CpuAccessMode::Write);
    assert(pMappedBuf);

    memcpy(pMappedBuf, data, size * typeSize);
    commandList->copyBuffer(gpuBuffer, 0, uploadBuffer, 0, size * typeSize);
    device->unmapBuffer(uploadBuffer);
  }

  void copyGpuBuffer(
      nvrhi::CommandListHandle commandList,
      nvrhi::BufferHandle destBuffer,
      nvrhi::BufferHandle srcBuffer,
      size_t countToCopy,
      size_t typeSize)
  {
    if (countToCopy == 0)
      return;
    commandList->copyBuffer(destBuffer, 0, srcBuffer, 0, countToCopy * typeSize);
  }

  void writeToGpuBuffer(
      nvrhi::CommandListHandle commandList,
      nvrhi::BufferHandle gpuBuffer,
      const void* data,
      size_t count,
      size_t typeSize,
      size_t destOffsetIndex)
  {
    if (count == 0)
      return;
    commandList->writeBuffer(gpuBuffer, data, count * typeSize, destOffsetIndex * typeSize);
  }
}