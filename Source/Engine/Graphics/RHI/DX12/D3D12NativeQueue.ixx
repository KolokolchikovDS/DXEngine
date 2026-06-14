module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
#include <string>
export module Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Foundation.Logger;
import Engine.Graphics.RHI.DX12.CheckError;


namespace dx12
{
  ID3D12CommandQueue* createNativeCommandQueue(ID3D12Device4* pDevice, const D3D12_COMMAND_LIST_TYPE type, std::wstring_view name)
  {
    ID3D12CommandQueue* pQueue;
    D3D12_COMMAND_QUEUE_DESC queueDesc;
    ZeroMemory(&queueDesc, sizeof(queueDesc));
    queueDesc.Flags    = D3D12_COMMAND_QUEUE_FLAG_NONE;
    queueDesc.Type     = type;
    queueDesc.NodeMask = 1;
    pDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&pQueue)) >> Check;
    pQueue->SetName(name.data()) >> Check;
    logInfo("Create ", name.data());
    return pQueue;
  }

  ID3D12CommandQueue* createGraphicQueue(ID3D12Device4* pDevice)
  {
    return createNativeCommandQueue(pDevice, D3D12_COMMAND_LIST_TYPE_DIRECT, L"Graphics Queue");
  }

  ID3D12CommandQueue* createComputeQueue(ID3D12Device4* pDevice)
  {
    return createNativeCommandQueue(pDevice, D3D12_COMMAND_LIST_TYPE_COMPUTE, L"Compute Queue");
  }

  ID3D12CommandQueue* createCopyQueue(ID3D12Device4* pDevice)
  {
    return createNativeCommandQueue(pDevice, D3D12_COMMAND_LIST_TYPE_COPY, L"Copy Queue");
  }


  template <D3D12_COMMAND_LIST_TYPE queueType>
  class CD3D12NativeQueue
  {
  public:
    explicit CD3D12NativeQueue(ID3D12Device4* pDevice)
    {
      static_assert(queueType == D3D12_COMMAND_LIST_TYPE_DIRECT || queueType == D3D12_COMMAND_LIST_TYPE_COMPUTE || queueType == D3D12_COMMAND_LIST_TYPE_COPY);

      if constexpr (queueType == D3D12_COMMAND_LIST_TYPE_DIRECT)
        m_pCommandQueue = createGraphicQueue(pDevice);
      else if constexpr (queueType == D3D12_COMMAND_LIST_TYPE_COMPUTE)
        m_pCommandQueue = createComputeQueue(pDevice);
      else if constexpr (queueType == D3D12_COMMAND_LIST_TYPE_COPY)
        m_pCommandQueue = createCopyQueue(pDevice);
    }

    D3D12_COMMAND_LIST_TYPE type() const { return m_type; }
    ID3D12CommandQueue* get() { return m_pCommandQueue; }
    const ID3D12CommandQueue* get() const { return m_pCommandQueue; }

  private:
    nvrhi::RefCountPtr<ID3D12CommandQueue> m_pCommandQueue;
    D3D12_COMMAND_LIST_TYPE m_type = queueType;
  };

  export using CD3D12GraphicsQueue = CD3D12NativeQueue<D3D12_COMMAND_LIST_TYPE_DIRECT>;
  export using CD3D12ComputeQueue  = CD3D12NativeQueue<D3D12_COMMAND_LIST_TYPE_COMPUTE>;
  export using CD3D12CopyQueue     = CD3D12NativeQueue<D3D12_COMMAND_LIST_TYPE_COPY>;
}