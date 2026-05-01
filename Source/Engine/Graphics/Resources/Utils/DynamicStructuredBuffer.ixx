module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Utils.DynamicStructuredBuffer;

import Engine.Graphics.Resources.Utils;
import Engine.Foundation.CoreTypes;

import <algorithm>;


namespace gfx
{
  export template <typename Type, size_t numBuffs = 1>
  class CDynamicStructuredBuffer
  {
    static_assert(numBuffs > 0);

  public:
    explicit CDynamicStructuredBuffer(nvrhi::IDevice* device, const FString& name, size_t initialCapacity = 128);

    size_t appendData(nvrhi::CommandListHandle commandList, const FVector<Type>& data);

    nvrhi::BufferHandle gpuBuffer(size_t index = 0) const noexcept { return m_gpuBuffers[index]; }
    size_t size() const noexcept { return m_currentCount; }
    size_t capacity() const noexcept { return m_capacity; }

    void updateData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const FVector<Type>& data);
    void updateData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const void* data, size_t size);

  private:
    void resize(nvrhi::CommandListHandle commandList, size_t neededCapacity);


    nvrhi::IDevice* m_device;
    FString m_debugName;
    size_t m_capacity;
    size_t m_currentCount;
    FArray<nvrhi::BufferHandle, numBuffs> m_gpuBuffers;
  };


  template <typename Type, size_t numBuffs>
  CDynamicStructuredBuffer<Type, numBuffs>::CDynamicStructuredBuffer(
      nvrhi::IDevice* device,
      const FString& name,
      size_t initialCapacity)
    : m_device{device},
      m_debugName{name},
      m_capacity{initialCapacity},
      m_currentCount{0}
  {
    for (size_t i     = 0; i < numBuffs; ++i)
      m_gpuBuffers[i] = createGpuStructuredBuffer<Type>(m_device, m_capacity, name + "StructuredBuffer");
  }

  template <typename Type, size_t numBuffs>
  size_t CDynamicStructuredBuffer<Type, numBuffs>::appendData(nvrhi::CommandListHandle commandList, const FVector<Type>& data)
  {
    if (data.empty())
      return m_currentCount;

    auto countToAdd = data.size();
    auto newCount   = m_currentCount + countToAdd;

    if (newCount > m_capacity)
      resize(commandList, newCount);

    for (size_t i = 0; i < numBuffs; ++i)
      writeToGpuBuffer<Type>(commandList, m_gpuBuffers[i], data.data(), countToAdd, m_currentCount);

    auto retOffset = m_currentCount;
    m_currentCount = newCount;
    return retOffset;
  }

  template <typename Type, size_t numBuffs>
  void CDynamicStructuredBuffer<Type, numBuffs>::updateData(
      nvrhi::CommandListHandle commandList,
      size_t bufferIndex,
      const FVector<Type>& data)
  {
    assert(bufferIndex < numBuffs);
    assert(data.size() <= m_capacity);

    writeToGpuBuffer<Type>(commandList, m_gpuBuffers[bufferIndex], data.data(), data.size(), 0);
  }

  template <typename Type, size_t numBuffs>
  void CDynamicStructuredBuffer<Type, numBuffs>::updateData(
      nvrhi::CommandListHandle commandList,
      size_t bufferIndex,
      const void* data,
      size_t size)
  {
    assert(bufferIndex < numBuffs);
    assert(size <= m_capacity);

    writeToGpuBuffer<Type>(commandList, m_gpuBuffers[bufferIndex], data, size, 0);
  }

  template <typename Type, size_t numBuffs>
  void CDynamicStructuredBuffer<Type, numBuffs>::resize(nvrhi::CommandListHandle commandList, size_t neededCapacity)
  {
    auto candidateCapacity1 = static_cast<double>(neededCapacity) * 1.2;
    auto candidateCapacity2 = static_cast<double>(m_capacity) * 1.5;
    auto maxCapacity        = std::max(candidateCapacity1, candidateCapacity2);
    auto newCapacity        = static_cast<size_t>(maxCapacity);

    if (newCapacity < 128)
      newCapacity = 128;

    FArray<nvrhi::BufferHandle, numBuffs> newBuffers;
    for (size_t i   = 0; i < numBuffs; ++i)
      newBuffers[i] = createGpuStructuredBuffer<Type>(m_device, newCapacity, m_debugName);

    if (m_currentCount > 0)
      for (size_t i = 0; i < numBuffs; ++i)
        copyGpuBuffer<Type>(commandList, newBuffers[i], m_gpuBuffers[i], m_currentCount);

    m_gpuBuffers = newBuffers;
    m_capacity   = newCapacity;
  }
}