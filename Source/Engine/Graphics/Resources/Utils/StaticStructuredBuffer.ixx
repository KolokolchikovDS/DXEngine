module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Utils.StaticStructuredBuffer;

import Engine.Graphics.Resources.Utils;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  export template <typename Type, size_t numBuffs, size_t countTypes>
  class CStaticStructuredBuffer
  {
    static_assert(numBuffs > 0);
    static_assert(countTypes > 0);
    
  public:
    explicit CStaticStructuredBuffer(nvrhi::IDevice* device, const FString& name)
      : m_device{device}
    {
      for (size_t i = 0; i < numBuffs; ++i)
      {
        m_uploadBuffers[i] = createUploadBuffer<Type>(m_device, countTypes, name + "UploadBuffer");
        m_gpuBuffers[i]    = createGpuStructuredBuffer<Type>(m_device, countTypes, name + "StructuredBuffer");
      }
    }

    void updateBufferData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const FVector<Type>& data)
    {
      assert(bufferIndex >= 0 && bufferIndex < numBuffs);
      assert(data.size() < countTypes);
      
      updateGpuBuffer<Type>(
          m_device,
          commandList,
          m_uploadBuffers[bufferIndex],
          m_gpuBuffers[bufferIndex],
          data.data(),
          data.size());
    }

    void updateBufferData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const void* data, size_t size)
    {
      assert(bufferIndex >= 0 && bufferIndex < numBuffs);
      assert(size < countTypes);
      
      updateGpuBuffer<Type>(
          m_device,
          commandList,
          m_uploadBuffers[bufferIndex],
          m_gpuBuffers[bufferIndex],
          data,
          size);
    }

    nvrhi::BufferHandle gpuBuffer(size_t index) const noexcept { return m_gpuBuffers[index];}

  private:
    nvrhi::IDevice* m_device;

    FArray<nvrhi::BufferHandle, numBuffs> m_uploadBuffers;
    FArray<nvrhi::BufferHandle, numBuffs> m_gpuBuffers;
  };
}