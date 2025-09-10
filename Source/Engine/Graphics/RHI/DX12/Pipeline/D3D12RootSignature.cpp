module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dx12.h>
#include <wrl.h>

module Engine.Graphics.RHI.DX12.Pipeline.RootSignature;
import Engine.Graphics.RHI.DX12.StaticSamplers;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <cassert>;


dx12::CD3D12RootParameter::CD3D12RootParameter()
{
  m_rootParam.ParameterType = (D3D12_ROOT_PARAMETER_TYPE)0xFFFFFFFF;
}

dx12::CD3D12RootParameter::~CD3D12RootParameter()
{
  clear();
}

void dx12::CD3D12RootParameter::clear() noexcept
{
  if (m_rootParam.ParameterType == D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE)
    delete[] m_rootParam.DescriptorTable.pDescriptorRanges;
  m_rootParam.ParameterType = (D3D12_ROOT_PARAMETER_TYPE)0xFFFFFFFF;
}

void dx12::CD3D12RootParameter::initAsConstants(uint32 reg, uint32 numDwords, D3D12_SHADER_VISIBILITY visibility, uint32 space) noexcept
{
  m_rootParam.ParameterType            = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  m_rootParam.ShaderVisibility         = visibility;
  m_rootParam.Constants.Num32BitValues = numDwords;
  m_rootParam.Constants.ShaderRegister = reg;
  m_rootParam.Constants.RegisterSpace  = space;
}

void dx12::CD3D12RootParameter::initAsConstantBuffer(uint32 reg, D3D12_SHADER_VISIBILITY visibility, uint32 space) noexcept
{
  m_rootParam.ParameterType             = D3D12_ROOT_PARAMETER_TYPE_CBV;
  m_rootParam.ShaderVisibility          = visibility;
  m_rootParam.Descriptor.ShaderRegister = reg;
  m_rootParam.Descriptor.RegisterSpace  = space;
}

void dx12::CD3D12RootParameter::initAsBufferSrv(uint32 reg, D3D12_SHADER_VISIBILITY visibility, uint32 space) noexcept
{
  m_rootParam.ParameterType             = D3D12_ROOT_PARAMETER_TYPE_SRV;
  m_rootParam.ShaderVisibility          = visibility;
  m_rootParam.Descriptor.ShaderRegister = reg;
  m_rootParam.Descriptor.RegisterSpace  = space;
}

void dx12::CD3D12RootParameter::initAsBufferUav(uint32 reg, D3D12_SHADER_VISIBILITY visibility, uint32 space) noexcept
{
  m_rootParam.ParameterType             = D3D12_ROOT_PARAMETER_TYPE_UAV;
  m_rootParam.ShaderVisibility          = visibility;
  m_rootParam.Descriptor.ShaderRegister = reg;
  m_rootParam.Descriptor.RegisterSpace  = space;
}

void dx12::CD3D12RootParameter::initAsDescriptorRange(
    D3D12_DESCRIPTOR_RANGE_TYPE Type,
    uint32 reg,
    uint32 Count,
    D3D12_SHADER_VISIBILITY visibility,
    uint32 space) noexcept
{
  initAsDescriptorTable(1, visibility);
  setTableRange(0, Type, reg, Count, space);
}

void dx12::CD3D12RootParameter::initAsDescriptorTable(uint32 RangeCount, D3D12_SHADER_VISIBILITY visibility)
{
  m_rootParam.ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  m_rootParam.ShaderVisibility                    = visibility;
  m_rootParam.DescriptorTable.NumDescriptorRanges = RangeCount;
  m_rootParam.DescriptorTable.pDescriptorRanges   = new D3D12_DESCRIPTOR_RANGE[RangeCount];
}

void dx12::CD3D12RootParameter::setTableRange(uint32 RangeIndex, D3D12_DESCRIPTOR_RANGE_TYPE Type, uint32 reg, uint32 Count, uint32 space) const
{
  const auto pRange                         = const_cast<D3D12_DESCRIPTOR_RANGE*>(m_rootParam.DescriptorTable.pDescriptorRanges + RangeIndex);
  pRange->RangeType                         = Type;
  pRange->NumDescriptors                    = Count;
  pRange->BaseShaderRegister                = reg;
  pRange->RegisterSpace                     = space;
  pRange->OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
}


dx12::CD3D12RootSignature::CD3D12RootSignature(const WString& name, uint32 size)
  : m_name(name)
{
  for (size_t i = 0; i < size; i++)
    m_params.emplace_back();
}

dx12::CD3D12RootParameter* dx12::CD3D12RootSignature::getParam(size_t entryIndex)
{
  if (isIndexValid(entryIndex))
    return &m_params[entryIndex];
  return nullptr;
}

const dx12::CD3D12RootParameter* dx12::CD3D12RootSignature::getParam(size_t entryIndex) const
{
  if (isIndexValid(entryIndex))
    return &m_params[entryIndex];
  return nullptr;
}

void dx12::CD3D12RootSignature::finalize(D3D12_ROOT_SIGNATURE_FLAGS Flags)
{
  if (m_bIsFinalized)
    return;

  auto staticSamplers = getStaticSamplers();

  CD3DX12_ROOT_SIGNATURE_DESC rootSigDesc(
      (uint32)m_params.size(),
      (const D3D12_ROOT_PARAMETER*)m_params.data(),
      (uint32)staticSamplers.size(),
      staticSamplers.data(),
      Flags);

  Microsoft::WRL::ComPtr<ID3DBlob> serializedRootSig = nullptr;
  Microsoft::WRL::ComPtr<ID3DBlob> errorBlob = nullptr;
  HRESULT hr = D3D12SerializeRootSignature(&rootSigDesc, D3D_ROOT_SIGNATURE_VERSION_1, serializedRootSig.GetAddressOf(), errorBlob.GetAddressOf());

  if (errorBlob != nullptr)
  {
    ::OutputDebugStringA((char*)errorBlob->GetBufferPointer());
  }
  hr >> Check;

  CD3D12Device::getDevice()->CreateRootSignature(
      0,
      serializedRootSig->GetBufferPointer(),
      serializedRootSig->GetBufferSize(),
      IID_PPV_ARGS(m_pRootSignature.GetAddressOf())) >> Check;

  m_bIsFinalized = true;
}

bool dx12::CD3D12RootSignature::isIndexValid(size_t entryIndex) const noexcept
{
  assert(entryIndex < m_params.size());
  if (entryIndex >= m_params.size())
  {
    logError("Index is out of range");
    return false;
  }
  return true;
}