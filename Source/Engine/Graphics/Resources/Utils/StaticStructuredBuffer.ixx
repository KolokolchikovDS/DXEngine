module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Utils.StaticStructuredBuffer;

import Engine.Graphics.Resources.Utils;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  export template <typename Type, size_t numBuffs = 1>
  class CStaticStructuredBuffer
  {
    static_assert(numBuffs > 0);

  public:
    explicit CStaticStructuredBuffer(nvrhi::IDevice* device, const FString& name, size_t count = 128)
      : m_device{device},
        m_count{count}
    {
      for (size_t i = 0; i < numBuffs; ++i)
      {
        m_uploadBuffers[i] = createUploadBuffer<Type>(m_device, m_count, name + "UploadBuffer");
        m_gpuBuffers[i]    = createGpuStructuredBuffer<Type>(m_device, m_count, name + "StructuredBuffer");
      }
    }

    void updateData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const FVector<Type>& data)
    {
      assert(bufferIndex < numBuffs);
      assert(data.size() <= m_count);

      updateGpuBuffer<Type>(
          m_device,
          commandList,
          m_uploadBuffers[bufferIndex],
          m_gpuBuffers[bufferIndex],
          data.data(),
          data.size());
    }

    void updateData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const void* data, size_t size)
    {
      assert(bufferIndex < numBuffs);
      assert(size <= m_count);

      updateGpuBuffer<Type>(
          m_device,
          commandList,
          m_uploadBuffers[bufferIndex],
          m_gpuBuffers[bufferIndex],
          data,
          size);
    }

    nvrhi::BufferHandle gpuBuffer(size_t index) const noexcept { return m_gpuBuffers[index]; }

  private:
    nvrhi::IDevice* m_device;
    size_t m_count;
    FArray<nvrhi::BufferHandle, numBuffs> m_uploadBuffers;
    FArray<nvrhi::BufferHandle, numBuffs> m_gpuBuffers;
  };
}