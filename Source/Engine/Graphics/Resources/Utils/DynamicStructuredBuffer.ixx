module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Utils.DynamicStructuredBuffer;

import Engine.Graphics.Resources.Utils;
import Engine.Foundation.CoreTypes;

import <algorithm>;

namespace gfx
{
  export template <typename Type>
  class CDynamicStructuredBuffer
  {
  public:
    explicit CDynamicStructuredBuffer(nvrhi::IDevice* device, const FString& name, size_t initialCapacity = 1024);

    size_t appendData(nvrhi::CommandListHandle commandList, const FVector<Type>& data);

    nvrhi::BufferHandle gpuBuffer() const noexcept { return m_gpuBuffer; }
    size_t size() const noexcept { return m_currentCount; }
    size_t capacity() const noexcept { return m_capacity; }

  private:
    void resize(nvrhi::CommandListHandle commandList, size_t neededCapacity);

    nvrhi::IDevice* m_device;
    FString m_debugName;

    size_t m_capacity;
    size_t m_currentCount;

    nvrhi::BufferHandle m_gpuBuffer;
  };


  template <typename Type>
  CDynamicStructuredBuffer<Type>::CDynamicStructuredBuffer(nvrhi::IDevice* device, const FString& name, size_t initialCapacity)
    : m_device{device},
      m_debugName{name},
      m_capacity{initialCapacity},
      m_currentCount{0}
  {
    if (m_capacity > 0)
      m_gpuBuffer = createGpuStructuredBuffer<Type>(m_device, m_capacity, m_debugName);
  }

  template <typename Type>
  size_t CDynamicStructuredBuffer<Type>::appendData(nvrhi::CommandListHandle commandList, const FVector<Type>& data)
  {
    if (data.empty())
      return m_currentCount;

    size_t countToAdd = data.size();
    size_t newCount   = m_currentCount + countToAdd;

    if (newCount > m_capacity)
      resize(commandList, newCount);

    writeToGpuBuffer<Type>(
        commandList,
        m_gpuBuffer,
        data.data(),
        countToAdd,
        m_currentCount);

    size_t retOffset = m_currentCount;
    m_currentCount   = newCount;
    return retOffset;
  }

  template <typename Type>
  void CDynamicStructuredBuffer<Type>::resize(nvrhi::CommandListHandle commandList, size_t neededCapacity)
  {
    auto candidateCapacity1 = static_cast<double>(neededCapacity) * 1.2;
    auto candidateCapacity2 = static_cast<double>(m_capacity) * 1.5;
    auto maxCapacity = std::max(candidateCapacity1, candidateCapacity2);
    size_t newCapacity = static_cast<size_t>(maxCapacity);

    if (newCapacity < 128)
      newCapacity = 128;

    nvrhi::BufferHandle newBuffer = createGpuStructuredBuffer<Type>(
        m_device,
        newCapacity,
        m_debugName);

    if (m_currentCount > 0 && m_gpuBuffer)
      copyGpuBuffer<Type>(commandList, newBuffer, m_gpuBuffer, m_currentCount);

    m_gpuBuffer = newBuffer;
    m_capacity  = newCapacity;
  }
}