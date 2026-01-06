module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Utils;

import Engine.Foundation.CoreTypes;

export namespace gfx
{
  template <typename Type>
 nvrhi::BufferHandle createUploadBuffer(nvrhi::DeviceHandle device, int32 countTypes, const FString& debugName)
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
  nvrhi::BufferHandle createGpuStructuredBuffer(nvrhi::DeviceHandle device, int32 countTypes, const FString& debugName)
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
  
  template <typename Type, size_t numBuffs, size_t countTypes>
  class CStaticStructuredBuffer
  {
    static_assert(numBuffs > 0);
    static_assert(countTypes > 0);
    
  public:
    explicit CStaticStructuredBuffer(nvrhi::IDevice* device, const FString& name)
      : m_device{device}
    {
      for (int i = 0; i < numBuffs; ++i)
      {
        m_uploadBuffers[i] = createUploadBuffer<Type>(m_device, countTypes, name + "UploadBuffer");
        m_gpuBuffers[i]    = createGpuStructuredBuffer<Type>(m_device, countTypes, name + "StructuredBuffer");
      }
    }

    void updateBufferData(int8 bufferIndex, const FVector<Type>& data)
    {
      assert(bufferIndex >= 0 && bufferIndex < numBuffs);
      assert(data.size() < countTypes);
      
      updateGpuBuffer<Type>(
          m_device,
          m_uploadBuffers[bufferIndex],
          m_gpuBuffers[bufferIndex],
          data.data(),
          data.size());
    }

    nvrhi::BufferHandle gpuBuffer(int8 index) const noexcept { return m_gpuBuffers[index];}

  private:
    nvrhi::IDevice* m_device;

    FArray<nvrhi::BufferHandle, numBuffs> m_uploadBuffers;
    FArray<nvrhi::BufferHandle, numBuffs> m_gpuBuffers;
  };
}