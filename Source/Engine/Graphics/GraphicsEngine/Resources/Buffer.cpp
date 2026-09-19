module;
#include <tbb/scalable_allocator.h>
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
#include <algorithm>
module Engine.Graphics.Buffer;

import Engine.Graphics.Utils;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  namespace
  {
    constexpr size_t c_minBufferCapacity = 128;

    void createBuffers(
        FVector<nvrhi::BufferHandle>& result,
        EBufferType bufferType,
        size_t numBuffs,
        nvrhi::IDevice* device,
        size_t capacity,
        size_t typeSize,
        const FString& name)
    {
      for (size_t idx = 0; idx < numBuffs; ++idx)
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
          case EBufferType::RawRayTracingSrv:
            result.push_back(createRawRayTracingBuffer(device, capacity, typeSize, name + "RawRayTracingBuffer"));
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
  }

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

    for (size_t idx = 0; idx < m_gpuBuffers.size(); ++idx)
      writeToGpuBuffer(commandList, m_gpuBuffers[idx], data, countToAdd, m_typeSize, m_currentCount);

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
    if (bufferIndex < m_gpuBuffers.size())
    {
      if (count > m_capacity)
        resize(commandList, count);
      writeToGpuBuffer(commandList, m_gpuBuffers[bufferIndex], data, count, m_typeSize, 0);
    }
  }

  void CBuffer::reserve(nvrhi::CommandListHandle commandList, size_t count)
  {
    if (count > m_capacity)
      resize(commandList, count);
  }

  void CBuffer::resize(nvrhi::CommandListHandle commandList, size_t neededCapacity)
  {
    auto candidateCapacity1 = static_cast<double>(neededCapacity) * 1.2;
    auto candidateCapacity2 = static_cast<double>(m_capacity) * 1.5;
    auto maxCapacity        = std::max(candidateCapacity1, candidateCapacity2);
    auto newCapacity        = static_cast<size_t>(maxCapacity);

    if (newCapacity < c_minBufferCapacity)
      newCapacity = c_minBufferCapacity;

    const auto buffersCount = m_gpuBuffers.size();

    FVector<nvrhi::BufferHandle> newBuffers;
    newBuffers.reserve(buffersCount);
    createBuffers(newBuffers, m_bufferType, buffersCount, m_device, newCapacity, m_typeSize, m_debugName);

    if (m_currentCount > 0)
      for (size_t idx = 0; idx < buffersCount; ++idx)
        copyGpuBuffer(commandList, newBuffers[idx], m_gpuBuffers[idx], m_currentCount, m_typeSize);

    m_gpuBuffers = newBuffers;
    m_capacity   = newCapacity;
  }
}