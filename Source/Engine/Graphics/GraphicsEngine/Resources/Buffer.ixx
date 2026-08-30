module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
#include <algorithm>
export module Engine.Graphics.Buffer;

import Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export enum class EBufferType
  {
    StructuredSrv,
    StructuredUav,
    RawSrv,
    RawUav,
    Constant,
    StructuredIndirectSrv,
    StructuredIndirectUav,
  };

  void createBuffers(
      FVector<nvrhi::BufferHandle>& result,
      EBufferType bufferType,
      size_t numBuffs,
      nvrhi::IDevice* device,
      size_t capacity,
      size_t typeSize,
      const FString& name)
  {
    for (size_t index = 0; index < numBuffs; ++index)
    {
      switch (bufferType)
      {
        case EBufferType::StructuredSrv:
          result.push_back(createStructuredBuffer(device, capacity, typeSize, name + "StructuredBuffer", false, false));
          break;
        case EBufferType::StructuredUav:
          result.push_back(createStructuredBuffer(device, capacity, typeSize, name + "StructuredBuffer", true, false));
          break;
        case EBufferType::RawSrv:
          result.push_back(createRawBuffer(device, capacity, typeSize, name + "RawBuffer", false));
          break;
        case EBufferType::RawUav:
          result.push_back(createRawBuffer(device, capacity, typeSize, name + "RawBuffer", true));
          break;
        case EBufferType::Constant:
          result.push_back(createConstantBuffer(device, typeSize, name + "ConstantBuffer"));
          break;
        case EBufferType::StructuredIndirectSrv:
          result.push_back(createStructuredBuffer(device, capacity, typeSize, name + "StructuredBuffer", false, true));
          break;
        case EBufferType::StructuredIndirectUav:
          result.push_back(createStructuredBuffer(device, capacity, typeSize, name + "StructuredBuffer", true, true));
          break;
        default: NOT_IMPLEMENTED()
      }
    }
  }

  export class CBuffer
  {
  public:
    explicit CBuffer(
        nvrhi::IDevice* device,
        EBufferType bufferType,
        const FString& name,
        size_t initialCapacity,
        size_t typeSize,
        size_t numBuffs);

    bool operator==(const CBuffer& other) const = default;

    nvrhi::BufferHandle handle(size_t index = 0) const noexcept { return m_gpuBuffers[index]; }
    size_t appendData(nvrhi::CommandListHandle commandList, const void* data, size_t count);
    void updateData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const void* data, size_t count);

    size_t handleCount() const noexcept { return m_gpuBuffers.size(); }
    size_t count() const noexcept { return m_currentCount; }
    size_t typeSize() const noexcept { return m_typeSize; }
    size_t capacity() const noexcept { return m_capacity; }
    EBufferType bufferType() const noexcept { return m_bufferType; }

  private:
    void resize(nvrhi::CommandListHandle commandList, size_t neededCapacity);

    nvrhi::IDevice* m_device;
    FString m_debugName;
    size_t m_capacity;
    size_t m_currentCount;
    FVector<nvrhi::BufferHandle> m_gpuBuffers;
    EBufferType m_bufferType;
    size_t m_typeSize;
  };

  CBuffer::CBuffer(
      nvrhi::IDevice* device,
      EBufferType bufferType,

      const FString& name,
      size_t initialCapacity,
      size_t typeSize,
      size_t numBuffs
      )
    : m_device{device},
      m_debugName{name},
      m_capacity{initialCapacity},
      m_currentCount{0},
      m_bufferType{bufferType},
      m_typeSize{typeSize}
  {
    if (numBuffs == 0)
      BROKEN_INVARIANT("Count of buffers must be grater than 0")

    m_gpuBuffers.reserve(numBuffs);
    createBuffers(m_gpuBuffers, bufferType, numBuffs, m_device, initialCapacity, typeSize, name);
  }

  size_t CBuffer::appendData(nvrhi::CommandListHandle commandList, const void* data, size_t count)
  {
    if (m_bufferType == EBufferType::Constant)
      return m_currentCount;

    if (count == 0)
      return m_currentCount;

    auto countToAdd = count;
    auto newCount   = m_currentCount + countToAdd;

    if (newCount > m_capacity)
      resize(commandList, newCount);

    for (size_t index = 0; index < m_gpuBuffers.size(); ++index)
      writeToGpuBuffer(commandList, m_gpuBuffers[index], data, countToAdd, m_typeSize, m_currentCount);

    auto retOffset = m_currentCount;
    m_currentCount = newCount;
    return retOffset;
  }

  void CBuffer::updateData(
      nvrhi::CommandListHandle commandList,
      size_t bufferIndex,
      const void* data,
      size_t count)
  {
    if (bufferIndex < m_gpuBuffers.size() && count <= m_capacity)
      writeToGpuBuffer(commandList, m_gpuBuffers[bufferIndex], data, count, m_typeSize, 0);
  }

  void CBuffer::resize(nvrhi::CommandListHandle commandList, size_t neededCapacity)
  {
    auto candidateCapacity1 = static_cast<double>(neededCapacity) * 1.2;
    auto candidateCapacity2 = static_cast<double>(m_capacity) * 1.5;
    auto maxCapacity        = std::max(candidateCapacity1, candidateCapacity2);
    auto newCapacity        = static_cast<size_t>(maxCapacity);

    if (newCapacity < 128)
      newCapacity = 128;

    const auto buffersCount = m_gpuBuffers.size();

    FVector<nvrhi::BufferHandle> newBuffers;
    newBuffers.reserve(buffersCount);
    createBuffers(newBuffers, m_bufferType, buffersCount, m_device, newCapacity, m_typeSize, m_debugName);

    if (m_currentCount > 0)
      for (size_t index = 0; index < buffersCount; ++index)
        copyGpuBuffer(commandList, newBuffers[index], m_gpuBuffers[index], m_currentCount, m_typeSize);

    m_gpuBuffers = newBuffers;
    m_capacity   = newCapacity;
  }
}