module;
#include <nvrhi/nvrhi.h>
#include <algorithm>
export module Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

export namespace gfx
{
  // Command lists of this engine are independent of each other and several of them are recorded at the
  // same time (the asset uploader keeps one open across a whole scene load while frames are recorded
  // on their own lists). The default parameters of NVRHI mark every list as an immediate one, which
  // the D3D12 backend ignores but its validation layer enforces by dropping the commands of the second
  // list that is open, so the lists are created without that mode.
  nvrhi::CommandListHandle createCommandList(nvrhi::DeviceHandle device)
  {
    return device->createCommandList(nvrhi::CommandListParameters{}.setEnableImmediateExecution(false));
  }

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

  // Geometry buffer of an acceleration structure: the vertex or index data a ray tracing build
  // reads. The automatic state tracking pins it in the build input state - the state both the build
  // and a shader that reads the raw data later need it in.
  nvrhi::BufferHandle createRawRayTracingBuffer(
      nvrhi::DeviceHandle device,
      size_t count,
      size_t typeSize,
      const FString& debugName)
  {
    nvrhi::BufferDesc desc;
    desc.byteSize                = typeSize * count;
    desc.debugName               = debugName;
    desc.canHaveRawViews         = true;
    desc.isAccelStructBuildInput = true;
    desc.enableAutomaticStateTracking(nvrhi::ResourceStates::AccelStructBuildInput);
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