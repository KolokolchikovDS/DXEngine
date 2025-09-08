module;
#include <d3d12.h>
#include <wrl.h>

module Engine.Graphics.RHI.DX12.Pipeline.Pso;
import Engine.Graphics.RHI.DX12.Pipeline.RootSignature;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Graphics.RHI.DX12.CheckError;
import <cassert>;


dx12::CD3D12Pso::CD3D12Pso(const CD3D12RootSignature& rootSig)
  : m_rootSignature(rootSig)
{
}

const dx12::CD3D12RootSignature& dx12::CD3D12Pso::getRootSignature() const
{
  return m_rootSignature;
}

ID3D12PipelineState* dx12::CD3D12Pso::getPso() noexcept
{
  assert(m_pso);
  return m_pso.Get();
}

const ID3D12PipelineState* dx12::CD3D12Pso::getPso() const noexcept
{
  assert(m_pso);
  return m_pso.Get();
}

dx12::CD3D12GraphicPso::CD3D12GraphicPso(const CD3D12RootSignature& rootSig)
  : dx12::CD3D12Pso(rootSig)
{
  ZeroMemory(&m_psoDesc, sizeof(m_psoDesc));
  m_psoDesc.NodeMask                = 1;
  m_psoDesc.SampleMask              = 0xFFFFFFFFu;
  m_psoDesc.SampleDesc.Count        = 1;
  m_psoDesc.InputLayout.NumElements = 0;
}

void dx12::CD3D12GraphicPso::setRenderTargetBlendDesc(const D3D12_RENDER_TARGET_BLEND_DESC& renderTarget, UINT slot)
{
  m_psoDesc.BlendState.RenderTarget[slot] = renderTarget;
}

void dx12::CD3D12GraphicPso::setBlendState(const D3D12_BLEND_DESC& BlendDesc)
{
  m_psoDesc.BlendState = BlendDesc;
}

void dx12::CD3D12GraphicPso::setRasterizerState(const D3D12_RASTERIZER_DESC& RasterizerDesc)
{
  m_psoDesc.RasterizerState = RasterizerDesc;
}

void dx12::CD3D12GraphicPso::setDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& DepthStencilDesc)
{
  m_psoDesc.DepthStencilState = DepthStencilDesc;
}

void dx12::CD3D12GraphicPso::setSampleMask(UINT SampleMask)
{
  m_psoDesc.SampleMask = SampleMask;
}

void dx12::CD3D12GraphicPso::setPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE TopologyType)
{
  assert(TopologyType != D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED, "Can't draw with undefined topology");
  m_psoDesc.PrimitiveTopologyType = TopologyType;
}

void dx12::CD3D12GraphicPso::setPrimitiveRestart(D3D12_INDEX_BUFFER_STRIP_CUT_VALUE IBProps)
{
  m_psoDesc.IBStripCutValue = IBProps;
}

void dx12::CD3D12GraphicPso::setFillMode(D3D12_FILL_MODE fillMode)
{
  m_psoDesc.RasterizerState.FillMode = fillMode;
}

void dx12::CD3D12GraphicPso::setCullMode(D3D12_CULL_MODE mode)
{
  m_psoDesc.RasterizerState.CullMode = mode;
}

void dx12::CD3D12GraphicPso::setNumberRenderTargets(UINT num)
{
  m_psoDesc.NumRenderTargets = num;
}

void dx12::CD3D12GraphicPso::setFrontCounterClockwise(bool state)
{
  m_psoDesc.RasterizerState.FrontCounterClockwise = state;
}

void dx12::CD3D12GraphicPso::setDepthFunc(D3D12_COMPARISON_FUNC func)
{
  m_psoDesc.DepthStencilState.DepthFunc = func;
}

void dx12::CD3D12GraphicPso::setDepthEnable(bool state)
{
  m_psoDesc.DepthStencilState.DepthEnable = state;
}

void dx12::CD3D12GraphicPso::setDepthWriteMask(D3D12_DEPTH_WRITE_MASK mask)
{
  m_psoDesc.DepthStencilState.DepthWriteMask = mask;
}

void dx12::CD3D12GraphicPso::setDepthTargetFormat(DXGI_FORMAT DSVFormat, UINT MsaaCount, UINT MsaaQuality)
{
  setRenderTargetFormats(0, nullptr, DSVFormat, MsaaCount, MsaaQuality);
}

void dx12::CD3D12GraphicPso::setRenderTargetFormat(DXGI_FORMAT RTVFormat, DXGI_FORMAT DSVFormat, UINT MsaaCount, UINT MsaaQuality)
{
  setRenderTargetFormats(1, &RTVFormat, DSVFormat, MsaaCount, MsaaQuality);
}

void dx12::CD3D12GraphicPso::setRenderTargetFormats(UINT NumRTVs, const DXGI_FORMAT* RTVFormats, DXGI_FORMAT DSVFormat, UINT MsaaCount, UINT MsaaQuality)
{
  assert(NumRTVs == 0 || RTVFormats != nullptr, "Null format array conflicts with non-zero length");
  for (UINT i = 0; i < NumRTVs; ++i)
  {
    assert(RTVFormats[i] != DXGI_FORMAT_UNKNOWN);
    m_psoDesc.RTVFormats[i] = RTVFormats[i];
  }
  for (UINT i               = NumRTVs; i < m_psoDesc.NumRenderTargets; ++i)
    m_psoDesc.RTVFormats[i] = DXGI_FORMAT_UNKNOWN;
  m_psoDesc.NumRenderTargets   = NumRTVs;
  m_psoDesc.DSVFormat          = DSVFormat;
  m_psoDesc.SampleDesc.Count   = MsaaCount;
  m_psoDesc.SampleDesc.Quality = MsaaQuality;
}

void dx12::CD3D12GraphicPso::finalize(const WString& name, const CD3D12InputLayout& inputLayouts)
{
  m_psoDesc.pRootSignature = m_rootSignature.getSignature();
  assert(m_psoDesc.pRootSignature);
  m_psoDesc.InputLayout = inputLayouts ? inputLayouts.getInputLayoutDescriptor() : D3D12_INPUT_LAYOUT_DESC{nullptr, 0};
  assert(m_psoDesc.DepthStencilState.DepthEnable != (m_psoDesc.DSVFormat == DXGI_FORMAT_UNKNOWN));
  CD3D12Device::getDevice()->CreateGraphicsPipelineState(&m_psoDesc, IID_PPV_ARGS(&m_pso)) >> Check;
  m_pso->SetName(name.c_str());
}

dx12::CD3D12ComputePso::CD3D12ComputePso(const CD3D12RootSignature& rootSig)
  : dx12::CD3D12Pso(rootSig)
{
  ZeroMemory(&m_psoDesc, sizeof(m_psoDesc));
  m_psoDesc.NodeMask = 1;
}

void dx12::CD3D12ComputePso::setPipelineStateFlags(D3D12_PIPELINE_STATE_FLAGS flags)
{
  m_psoDesc.Flags = flags;
}

void dx12::CD3D12ComputePso::finalize(const WString& name)
{
  m_psoDesc.pRootSignature = m_rootSignature.getSignature();
  assert(m_psoDesc.pRootSignature);

  CD3D12Device::getDevice()->CreateComputePipelineState(&m_psoDesc, IID_PPV_ARGS(&m_pso)) >> Check;
  m_pso->SetName(name.c_str());
}