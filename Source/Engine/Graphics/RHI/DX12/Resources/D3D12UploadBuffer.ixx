module;
#include <d3d12.h>
#include <d3dx12.h>
export module Engine.Graphics.RHI.DX12.Resources.CD3D12Texture;
import Engine.Graphics.RHI.DX12.Resources.GpuResource;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Graphics.RHI.DX12.Utils;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <cassert>;

namespace dx12
{
  template <typename T>
  class CD3D12UploadBuffer : public CD3D12GpuResource
  {
  public:
    CD3D12UploadBuffer(const WString& name, uint32 elementCount, bool isConstantBuffer)
      : m_bIsConstantBuffer(isConstantBuffer)
    {
      isConstantBuffer ? m_elementByteSize = CD3D12Utils::calcConstantBufferByteSize(sizeof(T)) : m_elementByteSize = sizeof(T);
      auto HeapUploadProp                  = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
      auto BufferDesc                      = CD3DX12_RESOURCE_DESC::Buffer(m_elementByteSize * elementCount);
      createResource(name, &HeapUploadProp, D3D12_HEAP_FLAG_NONE, &BufferDesc, D3D12_RESOURCE_STATE_GENERIC_READ);
      getResource()->Map(0, nullptr, reinterpret_cast<void**>(&m_mappedData)) >> Check;
    }

    CD3D12UploadBuffer(const CD3D12UploadBuffer& rhs)            = delete;
    CD3D12UploadBuffer& operator=(const CD3D12UploadBuffer& rhs) = delete;

    ~CD3D12UploadBuffer() override
    {
      if (resourceIsInitialized())
      {
        getResource()->Unmap(0, nullptr);
        destroyResource();
      }
      m_mappedData = nullptr;
    }

    void copyData(int elementIndex, const T& data)
    {
      if (elementIndex < 0)
      {
        logError("Invalid element index in CopyData.");
        assert(false);
      }
      memcpy(&m_mappedData[elementIndex * m_elementByteSize], &data, sizeof(T));
    }

  private:
    BYTE* m_mappedData       = nullptr;
    uint32 m_elementByteSize = 0;
    bool m_bIsConstantBuffer = false;
  };
}