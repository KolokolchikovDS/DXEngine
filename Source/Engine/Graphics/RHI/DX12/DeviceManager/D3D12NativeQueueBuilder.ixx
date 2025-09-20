module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.DeviceManager:NativeQueueBuilder;
import Engine.Foundation.Logger;
import :CheckError;
import <string>;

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

  export ID3D12CommandQueue* createGraphicQueue(ID3D12Device4* pDevice)
  {
    return createNativeCommandQueue(pDevice, D3D12_COMMAND_LIST_TYPE_DIRECT, L"Graphics Queue");
  }

  export ID3D12CommandQueue* createComputeQueue(ID3D12Device4* pDevice)
  {
    return createNativeCommandQueue(pDevice, D3D12_COMMAND_LIST_TYPE_COMPUTE, L"Compute Queue");
  }

  export ID3D12CommandQueue* createCopyQueue(ID3D12Device4* pDevice)
  {
    return createNativeCommandQueue(pDevice, D3D12_COMMAND_LIST_TYPE_COPY, L"Copy Queue");
  }
}