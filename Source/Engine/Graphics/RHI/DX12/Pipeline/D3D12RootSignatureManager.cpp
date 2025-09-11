module;
#include <d3d12.h>
module Engine.Graphics.RHI.DX12.Pipeline.RootSignatureManager;
import Engine.Graphics.RHI.DX12.Pipeline.RootSignature;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;


dx12::CD3D12RootSignatureManager::CD3D12RootSignatureManager()
{
  buildBaseRootSignature();
  buildPostProcessRootSignature();
  buildBilateralBlurRootSignature();
}

dx12::CD3D12RootSignatureManager::~CD3D12RootSignatureManager() = default;

dx12::CD3D12RootSignature* dx12::CD3D12RootSignatureManager::getRootSignature(const WString& name)
{
  if (checkContains(name))
    return m_rootSignatures.at(name).get();
  return nullptr;
}

const dx12::CD3D12RootSignature* dx12::CD3D12RootSignatureManager::getRootSignature(const WString& name) const
{
  if (checkContains(name))
    return m_rootSignatures.at(name).get();
  return nullptr;
}

void dx12::CD3D12RootSignatureManager::buildBaseRootSignature()
{
  WString name      = L"base";
  auto pBaseRootSig = std::make_unique<CD3D12RootSignature>(name, 5);
  pBaseRootSig->getParam(0)->initAsDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0, 1, D3D12_SHADER_VISIBILITY_PIXEL);
  pBaseRootSig->getParam(1)->initAsConstantBuffer(0);
  pBaseRootSig->getParam(2)->initAsConstantBuffer(1);
  pBaseRootSig->getParam(3)->initAsConstantBuffer(2);
  pBaseRootSig->getParam(4)->initAsDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1, D3D12_SHADER_VISIBILITY_PIXEL);
  pBaseRootSig->finalize();
  m_rootSignatures[name] = std::move(pBaseRootSig);
}

void dx12::CD3D12RootSignatureManager::buildPostProcessRootSignature()
{
  WString name          = L"postProcess";
  auto pPostProcRootSig = std::make_unique<CD3D12RootSignature>(name, 5);
  pPostProcRootSig->getParam(0)->initAsDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0, 1);
  pPostProcRootSig->getParam(1)->initAsDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1);
  pPostProcRootSig->getParam(2)->initAsDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 0, 1);
  pPostProcRootSig->finalize();
  m_rootSignatures[name] = std::move(pPostProcRootSig);
}

void dx12::CD3D12RootSignatureManager::buildBilateralBlurRootSignature()
{
  WString name           = L"bilateral";
  auto pBilateralRootSig = std::make_unique<CD3D12RootSignature>(name, 5);
  pBilateralRootSig->getParam(0)->initAsConstants(16, 0);
  pBilateralRootSig->getParam(1)->initAsDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0, 1);
  pBilateralRootSig->getParam(2)->initAsDescriptorRange(D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 0, 1);
  pBilateralRootSig->finalize();
  m_rootSignatures[name] = std::move(pBilateralRootSig);
}

bool dx12::CD3D12RootSignatureManager::checkContains(const WString& name) const
{
  if (m_rootSignatures.contains(name))
    return true;
  logError("The root signature ", name, " is not in the container");
  return false;
}