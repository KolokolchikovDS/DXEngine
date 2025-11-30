module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.InstanceDataManager;
import :IndexManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Constants;
import Engine.Foundation.Math;


namespace gfx
{
  struct SInstanceData
  {
    Matrix world;
  };

  constexpr int32 c_defaultBufferSize = 500'000;

  export class CInstanceDataManager
  {
  public:
    explicit CInstanceDataManager(nvrhi::IDevice* device)
      : m_device{device}
    {
      for (auto& pBuffer : m_instanceDataBuffer)
        pBuffer = createBuffer();
    }

    

  private:
    nvrhi::BufferHandle createBuffer() const
    {
      nvrhi::BufferDesc bd;
      bd.structStride = sizeof(SInstanceData);
      bd.byteSize     = c_defaultBufferSize * sizeof(SInstanceData);
      bd.debugName    = "Instance Data Buffer";

      nvrhi::BufferDesc bufferDesc;
      bufferDesc.byteSize         = sizeof(SInstanceData) * c_defaultBufferSize;
      bufferDesc.debugName        = "Instance Data Buffer";
      bufferDesc.structStride     = sizeof(SInstanceData);
      bufferDesc.canHaveRawViews  = true;
      bufferDesc.canHaveUAVs      = true;
      bufferDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
      bufferDesc.keepInitialState = true;

      return m_device->createBuffer(bufferDesc);
    }


    nvrhi::DeviceHandle m_device;

    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_instanceDataBuffer;
    CInstanceIndexManager m_indexManager;
    int8 m_currentIndex     = 0;
    const int8 m_numBuffers = core::c_numFrameBuffers;
  };
}