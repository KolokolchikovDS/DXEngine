module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

export namespace gfx
{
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