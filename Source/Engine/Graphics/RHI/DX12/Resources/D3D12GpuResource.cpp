module;
#include <d3dx12.h>
module Engine.Graphics.RHI.DX12.Resources.GpuResource;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Graphics.RHI.DX12.Command.List;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.StringUtils;
import <cassert>;

dx12::CD3D12GpuResource::CD3D12GpuResource(ID3D12Resource* pResource, D3D12_RESOURCE_STATES currentState)
  : m_resource(pResource),
    m_currentState(currentState)
{
  assert(pResource);
  if (!pResource)
  {
    logError("Invalid resource pointer passed to GpuResource constructor.");
    return;
  }
  m_gpuVirtualAddress = pResource->GetGPUVirtualAddress();
}

dx12::CD3D12GpuResource::CD3D12GpuResource(const CD3D12GpuResource& rhs)
  : m_resource(rhs.m_resource),
    m_currentState(rhs.m_currentState),
    m_gpuVirtualAddress(rhs.m_gpuVirtualAddress),
    m_versionId(rhs.m_versionId),
    m_name(rhs.m_name)
{
}

dx12::CD3D12GpuResource& dx12::CD3D12GpuResource::operator=(const CD3D12GpuResource& rhs)
{
  if (this != &rhs)
  {
    m_resource          = rhs.m_resource;
    m_currentState      = rhs.m_currentState;
    m_gpuVirtualAddress = rhs.m_gpuVirtualAddress;
    m_versionId         = rhs.m_versionId;
    m_name              = rhs.m_name;
  }
  return *this;
}

dx12::CD3D12GpuResource::CD3D12GpuResource(const CD3D12GpuResource&& rhs) noexcept
  : m_resource(std::exchange(rhs.m_resource, nullptr)),
    m_currentState(std::exchange(rhs.m_currentState, D3D12_RESOURCE_STATE_COMMON)),
    m_gpuVirtualAddress(std::exchange(rhs.m_gpuVirtualAddress, (D3D12_GPU_VIRTUAL_ADDRESS)0)),
    m_versionId(std::exchange(rhs.m_versionId, 0)),
    m_name(std::exchange(rhs.m_name, {}))
{
}

dx12::CD3D12GpuResource& dx12::CD3D12GpuResource::operator=(const CD3D12GpuResource&& rhs) noexcept
{
  if (this != &rhs)
  {
    m_resource          = std::exchange(rhs.m_resource, nullptr);
    m_currentState      = std::exchange(rhs.m_currentState, D3D12_RESOURCE_STATE_COMMON);
    m_gpuVirtualAddress = std::exchange(rhs.m_gpuVirtualAddress, (D3D12_GPU_VIRTUAL_ADDRESS)0);
    m_versionId         = std::exchange(rhs.m_versionId, 0);
    m_name              = std::exchange(rhs.m_name, {});
  }
  return *this;
}


void dx12::CD3D12GpuResource::setName(const WString& name)
{
  m_name = name;
  m_resource->SetName((m_name + utils::toWString(m_versionId)).c_str()) >> Check;
}

void dx12::CD3D12GpuResource::createResource(
    const WString& name,
    const D3D12_HEAP_PROPERTIES* pHeapProperties,
    D3D12_HEAP_FLAGS HeapFlags,
    const D3D12_RESOURCE_DESC* pDesc,
    D3D12_RESOURCE_STATES InitialResourceState,
    const D3D12_CLEAR_VALUE* pOptimizedClearValue)
{
  CD3D12Device::getDevice()->CreateCommittedResource(
      pHeapProperties,
      HeapFlags,
      pDesc,
      InitialResourceState,
      pOptimizedClearValue,
      IID_PPV_ARGS(&m_resource)) >> Check;
  m_currentState      = InitialResourceState;
  m_gpuVirtualAddress = m_resource->GetGPUVirtualAddress();
  setName(name);
}

void dx12::CD3D12GpuResource::createResource(
    const WString& name,
    const D3D12_HEAP_PROPERTIES* pHeapProperties,
    D3D12_HEAP_FLAGS HeapFlags,
    const D3D12_RESOURCE_DESC* pDesc,
    D3D12_RESOURCE_STATES InitialResourceState)
{
  CD3D12Device::getDevice()->CreateCommittedResource(pHeapProperties, HeapFlags, pDesc, InitialResourceState, nullptr, IID_PPV_ARGS(&m_resource)) >> Check;
  m_currentState      = InitialResourceState;
  m_gpuVirtualAddress = m_resource->GetGPUVirtualAddress();
  setName(name);
}

void dx12::CD3D12GpuResource::destroyResource()
{
  m_resource          = nullptr;
  m_gpuVirtualAddress = (D3D12_GPU_VIRTUAL_ADDRESS)0;
  m_currentState      = D3D12_RESOURCE_STATE_COMMON;
  ++m_versionId;
}

void dx12::CD3D12GpuResource::changeState(CD3D12CommandList* cmdList, D3D12_RESOURCE_STATES newState)
{
  if (newState == m_currentState)
  {
    logWarning("Current D3D12_RESOURCE_STATES is same new State");
    return;
  }
  auto resBar = CD3DX12_RESOURCE_BARRIER::Transition(m_resource.Get(), m_currentState, newState);
  cmdList->resourceBarrier(1, &resBar);
  m_currentState = newState;
}

void dx12::CD3D12GpuResource::setResource(const WString& name, ID3D12Resource* resource, D3D12_RESOURCE_STATES state)
{
  assert(resource);

  if (!resource)
    return;

  m_resource          = resource;
  m_gpuVirtualAddress = m_resource->GetGPUVirtualAddress();
  m_currentState      = state;
  setName(name);
}