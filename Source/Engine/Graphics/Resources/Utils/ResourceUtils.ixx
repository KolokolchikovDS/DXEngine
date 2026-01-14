module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Utils;

import Engine.Foundation.CoreTypes;

export namespace gfx
{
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
  nvrhi::BufferHandle createGpuStructuredBuffer(nvrhi::DeviceHandle device, size_t countTypes, const FString& debugName)
  {
    nvrhi::BufferDesc gpuDesc;
    gpuDesc.byteSize     = sizeof(Type) * countTypes;
    gpuDesc.structStride = sizeof(Type);
    gpuDesc.debugName    = debugName;
    gpuDesc.cpuAccess    = nvrhi::CpuAccessMode::None;
    gpuDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);
    gpuDesc.canHaveUAVs     = true;
    gpuDesc.canHaveRawViews = true;
    return device->createBuffer(gpuDesc);
  }

  template <typename Type>
  void updateGpuBuffer(
      nvrhi::DeviceHandle device,
      nvrhi::BufferHandle uploadBuffer,
      nvrhi::BufferHandle gpuBuffer,
      const void* data,
      size_t size)
  {
    auto pMappedBuf = device->mapBuffer(uploadBuffer, nvrhi::CpuAccessMode::Write);
    assert(pMappedBuf);

    memcpy(pMappedBuf, data, size * sizeof(Type));

    auto commandList = device->createCommandList();
    commandList->open();

    commandList->copyBuffer(
        gpuBuffer,
        0,
        uploadBuffer,
        0,
        size * sizeof(Type));

    commandList->close();

    device->executeCommandList(commandList); // TODO: return command list instead execute
    device->unmapBuffer(uploadBuffer);
  }

  template <typename Type>
  void copyGpuBuffer(
      nvrhi::DeviceHandle device,
      nvrhi::BufferHandle destBuffer,
      nvrhi::BufferHandle srcBuffer,
      size_t countToCopy)
  {
    if (countToCopy == 0)
      return;

    auto commandList = device->createCommandList();
    commandList->open();

    commandList->copyBuffer(
        destBuffer,
        0,
        srcBuffer,
        0,
        countToCopy * sizeof(Type));

    commandList->close();
    device->executeCommandList(commandList);
  }

  template <typename Type>
  void writeToGpuBuffer(
      nvrhi::DeviceHandle device,
      nvrhi::BufferHandle gpuBuffer,
      const void* data,
      size_t count,
      size_t destOffsetIndex = 0)
  {
    if (count == 0)
      return;

    auto commandList = device->createCommandList();
    commandList->open();

    commandList->writeBuffer(
        gpuBuffer,
        data,
        count * sizeof(Type),
        destOffsetIndex * sizeof(Type));

    commandList->close();
    device->executeCommandList(commandList);
  }
}