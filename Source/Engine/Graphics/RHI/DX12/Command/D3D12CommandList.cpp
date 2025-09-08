module;
#include <d3d12.h>
#include <wrl.h>

module Engine.Graphics.RHI.DX12.Command.List;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Foundation.Logger;
import <cassert>;
import <string>;


dx12::CD3D12CommandList::CD3D12CommandList(int32 id)
  : m_commandAllocator{id},
    m_id{id}
{
  CD3D12Device::getDevice8()->CreateCommandList(
      0,
      D3D12_COMMAND_LIST_TYPE_DIRECT,
      m_commandAllocator.getCommandListAllocator(),
      nullptr,
      IID_PPV_ARGS(m_pCommandList.GetAddressOf())) >> Check;
  assert(m_pCommandList);

  m_pCommandList->Close();
  m_bIsClosed             = true;
  const std::wstring name = L"Command List ID: " + std::to_wstring(m_id);
  m_pCommandList->SetName(name.c_str()) >> Check;
}

bool dx12::CD3D12CommandList::resetAllocatorAndCommandList(CD3D12Pso& pso, uint64 lastCompletedFenceValue)
{
  if (isOpen())
    return false;

  if (!m_commandAllocator.resetCommandAllocatorIfFenceComplited(lastCompletedFenceValue))
    return false;

  return resetCommandList(m_commandAllocator.getCommandListAllocator(), pso.getPso());
}

UINT64 dx12::CD3D12CommandList::getFenceValue() const noexcept
{
  return m_commandAllocator.getFenceValue();
}

void dx12::CD3D12CommandList::setFenceValue(uint64 value) noexcept
{
  m_commandAllocator.setFenceValue(value);
}

void dx12::CD3D12CommandList::resourceBarrier(uint32 numBarriers, const D3D12_RESOURCE_BARRIER* barriers) const
{
  if (isOpen())
    m_pCommandList->ResourceBarrier(numBarriers, barriers);
}

void dx12::CD3D12CommandList::clearRenderTargetView(
    D3D12_CPU_DESCRIPTOR_HANDLE renderTargetView,
    const FLOAT colorRGBA[4],
    uint32 numRects,
    const D3D12_RECT* rects) const
{
  if (isOpen())
    m_pCommandList->ClearRenderTargetView(renderTargetView, colorRGBA, numRects, rects);
}

void dx12::CD3D12CommandList::drawInstanced(uint32 vertexCountPerInstance, uint32 instanceCount, uint32 startVertexLocation, uint32 startInstanceLocation) const
{
  if (isOpen())
    m_pCommandList->DrawInstanced(vertexCountPerInstance, instanceCount, startVertexLocation, startInstanceLocation);
}

void dx12::CD3D12CommandList::setPipelineState(ID3D12PipelineState* pipelineState) const
{
  if (isOpen())
    m_pCommandList->SetPipelineState(pipelineState);
}

void dx12::CD3D12CommandList::setGraphicsRootSignature(ID3D12RootSignature* rootSignature) const
{
  if (isOpen())
    m_pCommandList->SetGraphicsRootSignature(rootSignature);
}

void dx12::CD3D12CommandList::setPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY primitiveTopology) const
{
  if (isOpen())
    m_pCommandList->IASetPrimitiveTopology(primitiveTopology);
}

void dx12::CD3D12CommandList::setVertexBuffers(uint32 startSlot, uint32 numViews, const D3D12_VERTEX_BUFFER_VIEW* views) const
{
  if (isOpen())
    m_pCommandList->IASetVertexBuffers(startSlot, numViews, views);
}

void dx12::CD3D12CommandList::setRenderTargets(
    uint32 numRtDescriptors,
    const D3D12_CPU_DESCRIPTOR_HANDLE* rtDescriptor,
    BOOL singleDescriptorHandle,
    const D3D12_CPU_DESCRIPTOR_HANDLE* depthStencilDescriptor) const
{
  if (isOpen())
    m_pCommandList->OMSetRenderTargets(numRtDescriptors, rtDescriptor, singleDescriptorHandle, depthStencilDescriptor);
}

void dx12::CD3D12CommandList::clearDepthStencilView(
    D3D12_CPU_DESCRIPTOR_HANDLE dsv,
    D3D12_CLEAR_FLAGS clearFlags,
    FLOAT depth,
    UINT8 stencil,
    uint32 numRects,
    const D3D12_RECT* pRects) const
{
  if (isOpen())
    m_pCommandList->ClearDepthStencilView(dsv, clearFlags, depth, stencil, numRects, pRects);
}

void dx12::CD3D12CommandList::setViewports(uint32 NumViewports, const D3D12_VIEWPORT* pViewports) const
{
  if (isOpen())
    m_pCommandList->RSSetViewports(1, pViewports);
}

void dx12::CD3D12CommandList::setScissorRects(uint32 NumRects, const D3D12_RECT* pRects) const
{
  if (isOpen())
    m_pCommandList->RSSetScissorRects(1, pRects);
}

bool dx12::CD3D12CommandList::isOpen() const
{
  if (!m_bIsClosed)
    return true;
  logError("CommandList: Attempt to add a command to a closed command list");
  return false;
}

bool dx12::CD3D12CommandList::resetCommandList(ID3D12CommandAllocator* allocator, ID3D12PipelineState* pipelineState)
{
  if (!allocator || !pipelineState)
  {
    logError("Invalid allocator or pipeline state");
    return false;
  }

  m_pCommandList->Reset(allocator, pipelineState) >> Check;
  m_bIsClosed = false;
  return true;
}

bool dx12::CD3D12CommandList::close()
{
  if (!isOpen())
    return false;

  if (isClosed())
    return false;

  m_pCommandList->Close() >> Check;
  m_bIsClosed = true;
  return true;
}