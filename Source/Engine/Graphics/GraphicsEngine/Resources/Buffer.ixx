module;
#include <tbb/scalable_allocator.h>
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Buffer;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export enum class EBufferType
  {
    StructuredSrv,
    StructuredUav,
    RawSrv,
    RawUav,
    RawRayTracingSrv,
    Constant,
    StructuredIndirectSrv,
    StructuredIndirectUav,
  };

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

    nvrhi::BufferHandle handle(size_t idx = 0) const noexcept { return m_gpuBuffers[idx]; }
    size_t appendData(nvrhi::CommandListHandle commandList, const void* data, size_t count);
    void updateData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const void* data, size_t count);
    void reserve(nvrhi::CommandListHandle commandList, size_t count);

    size_t handleCount() const noexcept { return m_gpuBuffers.size(); }
    size_t count() const noexcept { return m_currentCount; }
    size_t typeSize() const noexcept { return m_typeSize; }
    size_t capacity() const noexcept { return m_capacity; }
    EBufferType bufferType() const noexcept { return m_bufferType; }

    void swapHandles(CBuffer& other) { m_gpuBuffers.swap(other.m_gpuBuffers); }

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
}