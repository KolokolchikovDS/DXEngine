module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Utils.ConstantBuffer;

import Engine.Graphics.Resources.Utils;
import Engine.Foundation.CoreTypes;

import <algorithm>;


namespace gfx
{
  export template <typename Type, size_t numBuffs>
  class CConstantBuffer
  {
    static_assert(numBuffs > 0);

  public:
    explicit CConstantBuffer(nvrhi::IDevice* device, const FString& name);

    nvrhi::BufferHandle gpuBuffer(size_t index) const noexcept { return m_gpuBuffers[index]; }

    void updateData(nvrhi::CommandListHandle commandList, size_t bufferIndex, const Type& data);

  private:
    nvrhi::IDevice* m_device;
    FString m_debugName;
    FArray<nvrhi::BufferHandle, numBuffs> m_gpuBuffers;
  };

  template <typename Type, size_t numBuffs>
  CConstantBuffer<Type, numBuffs>::CConstantBuffer(nvrhi::IDevice* device, const FString& name)
    : m_device(device),
      m_debugName(name)
  {
  }

  template <typename Type, size_t numBuffs>
  void CConstantBuffer<Type, numBuffs>::updateData(
      nvrhi::CommandListHandle commandList,
      size_t bufferIndex,
      const Type& data)
  {
    assert(bufferIndex < numBuffs);
    writeToGpuBuffer<Type>(commandList, m_gpuBuffers[bufferIndex], data.data(), 1, 0);
  }
}