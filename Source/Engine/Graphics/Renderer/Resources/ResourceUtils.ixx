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
  
  template <typename Type>
  nvrhi::BufferHandle createUploadBuffer(nvrhi::DeviceHandle device, size_t countTypes, const FString& debugName)
  {
    nvrhi::BufferDesc uploadDesc;
    uploadDesc.byteSize     = sizeof(Type) * countTypes;
    uploadDesc.structStride = sizeof(Type);
    uploadDesc.debugName    = debugName;
    uploadDesc.cpuAccess    = nvrhi::CpuAccessMode::Write;
    uploadDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopySource);
    return device->createBuffer(uploadDesc);
  }

  template <typename Type>
  nvrhi::BufferHandle createStructuredBuffer(nvrhi::DeviceHandle device, size_t countTypes, const FString& debugName)
  {
    nvrhi::BufferDesc gpuDesc;
    gpuDesc.byteSize     = sizeof(Type) * countTypes;
    gpuDesc.structStride = sizeof(Type);
    gpuDesc.debugName    = debugName;
    gpuDesc.cpuAccess    = nvrhi::CpuAccessMode::None;
    gpuDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);
    return device->createBuffer(gpuDesc);
  }

  template <typename Type>
  nvrhi::BufferHandle createRawBuffer(nvrhi::DeviceHandle device, size_t countTypes, const FString& debugName)
  {
    auto desc = nvrhi::BufferDesc{}
                .setCanHaveRawViews(true)
                .setByteSize(sizeof(Type) * countTypes)
                .enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest)
                .setDebugName(debugName.data());
    return device->createBuffer(desc);
  }

  template <typename Type>
  nvrhi::BufferHandle createVolatileConstantBuffer(nvrhi::DeviceHandle device, size_t countTypes, const FString& debugName)
  {
    auto constantBufferDesc = nvrhi::BufferDesc()
                              .setByteSize(sizeof(Type))
                              .setIsConstantBuffer(true)
                              .setIsVolatile(true)
                              .setDebugName(debugName.data())
                              .enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);

    return device->createBuffer(constantBufferDesc);
  }

  template <typename Type>
  nvrhi::BufferHandle createConstantBuffer(nvrhi::DeviceHandle device, const FString& debugName)
  {
    auto constantBufferDesc = nvrhi::BufferDesc()
                              .setByteSize(sizeof(Type))
                              .setIsConstantBuffer(true)
                              .setDebugName(debugName.data())
                              .enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);

    return device->createBuffer(constantBufferDesc);
  }

  template <typename Type>
  void updateGpuBuffer(
      nvrhi::DeviceHandle device,
      nvrhi::CommandListHandle commandList,
      nvrhi::BufferHandle uploadBuffer,
      nvrhi::BufferHandle gpuBuffer,
      const void* data,
      size_t size)
  {
    auto pMappedBuf = device->mapBuffer(uploadBuffer, nvrhi::CpuAccessMode::Write);
    assert(pMappedBuf);

    memcpy(pMappedBuf, data, size * sizeof(Type));
    commandList->copyBuffer(gpuBuffer, 0, uploadBuffer, 0, size * sizeof(Type));
    device->unmapBuffer(uploadBuffer);
  }

  template <typename Type>
  void copyGpuBuffer(
      nvrhi::CommandListHandle commandList,
      nvrhi::BufferHandle destBuffer,
      nvrhi::BufferHandle srcBuffer,
      size_t countToCopy)
  {
    if (countToCopy == 0)
      return;
    commandList->copyBuffer(destBuffer, 0, srcBuffer, 0, countToCopy * sizeof(Type));
  }

  template <typename Type>
  void writeToGpuBuffer(
      nvrhi::CommandListHandle commandList,
      nvrhi::BufferHandle gpuBuffer,
      const void* data,
      size_t count,
      size_t destOffsetIndex = 0)
  {
    if (count == 0)
      return;
    commandList->writeBuffer(gpuBuffer, data, count * sizeof(Type), destOffsetIndex * sizeof(Type));
  }
}