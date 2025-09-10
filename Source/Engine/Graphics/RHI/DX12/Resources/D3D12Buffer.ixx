module;
#include <d3d12.h>
#include <wrl.h>
#include <d3dcompiler.h>
#include <d3dx12.h>
export module Engine.Graphics.RHI.DX12.Resources.Buffer;
import Engine.Graphics.RHI.DX12.Resources.GpuResource;
import Engine.Graphics.RHI.DX12.Command.List;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Foundation.CoreTypes;
import <memory>;
import <cassert>;

namespace dx12
{
  template <typename T>
  class Buffer
  {
  public:
    Buffer(const WString& name, CD3D12CommandList* cmdList, const Vector<T>& resource)
    {
      m_name       = name;
      m_bufferSize = resource.size() * sizeof(T);

      D3DCreateBlob(m_bufferSize, &m_bufferBlob) >> Check;
      CopyMemory(m_bufferBlob->GetBufferPointer(), resource.data(), m_bufferSize);

      m_bufferUploader = std::make_unique<CD3D12GpuResource>();
      m_bufferResource = std::make_unique<CD3D12GpuResource>(CreateDefaultBuffer(cmdList, resource.data(), m_bufferSize, m_bufferUploader));
    }

    ~Buffer() = default;

    UINT getBufferSize() const noexcept { return m_bufferSize; }
    D3D12_GPU_VIRTUAL_ADDRESS getResourceGpuVirtualAddress() const noexcept { return m_bufferResource->getGpuVirtualAddress(); }

  private:
    CD3D12GpuResource createDefaultBuffer(CD3D12CommandList* cmdList, const void* initData, UINT64 byteSize, CD3D12GpuResource* uploadBuffer) const
    {
      assert(cmdList && uploadBuffer && initData);

      CD3D12GpuResource buffer;
      const CD3DX12_RESOURCE_DESC ResDescBuf = CD3DX12_RESOURCE_DESC::Buffer(byteSize);
      const auto HeapPropDefault             = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
      buffer.createResource(m_name, &HeapPropDefault, D3D12_HEAP_FLAG_NONE, &ResDescBuf, D3D12_RESOURCE_STATE_COMMON);

      const auto HeapPropUpload = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
      uploadBuffer->createResource(L"Upload Buffer", &HeapPropUpload, D3D12_HEAP_FLAG_NONE, &ResDescBuf, D3D12_RESOURCE_STATE_GENERIC_READ);

      // Describe the data we want to copy into the default buffer.
      D3D12_SUBRESOURCE_DATA subResourceData = {};
      subResourceData.pData                  = initData;
      subResourceData.RowPitch               = byteSize;
      subResourceData.SlicePitch             = subResourceData.RowPitch;

      buffer.changeState(cmdList, D3D12_RESOURCE_STATE_COPY_DEST);

      UpdateSubresources<1>(cmdList->getCommandList(), buffer.getResource(), uploadBuffer->getResource(), 0, 0, 1, &subResourceData);
      buffer.changeState(cmdList, D3D12_RESOURCE_STATE_GENERIC_READ);
      return buffer;
    }

    std::unique_ptr<CD3D12GpuResource> m_bufferResource = nullptr;
    std::unique_ptr<CD3D12GpuResource> m_bufferUploader = nullptr;
    Microsoft::WRL::ComPtr<ID3DBlob> m_bufferBlob       = nullptr;
    size_t m_bufferSize                                 = 0;
    WString m_name{};
  };
}