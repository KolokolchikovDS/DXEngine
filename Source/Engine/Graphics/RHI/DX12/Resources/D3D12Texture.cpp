module;
#include <d3d12.h>
#include <wrl.h>
#include <DDSTextureLoader.h>
module Engine.Graphics.RHI.DX12.Resources.Texture;
import Engine.Graphics.RHI.DX12.Memory.HeapManager;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Graphics.RHI.DX12.Command.List;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <cassert>;

dx12::CD3D12Texture::CD3D12Texture(const WString& name, const WString& fileName, CD3D12CommandList* cmdList)
  : m_filename(fileName)
{
  assert(cmdList);
  loadFromFile(name, cmdList);
}

dx12::CD3D12Texture::~CD3D12Texture() = default;

void dx12::CD3D12Texture::loadFromFile(const WString& name, CD3D12CommandList* cmdList)
{
  Microsoft::WRL::ComPtr<ID3D12Resource> tempRes;
  //DirectX::CreateDDSTextureFromFile(CD3D12Device::getDevice(), cmdList->getCommandList(), m_filename.c_str(), tempRes, m_uploadHeap) >> Check;

  auto desc = tempRes->GetDesc();
  m_format   = desc.Format;
  m_width    = desc.Width;
  m_height   = desc.Height;

  setResource(name, tempRes.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
  buildDescriptors();
}


void dx12::CD3D12Texture::buildDescriptors()
{
  m_srvDescriptorHandle = CD3D12DescriptorHeapManager::allocateCbvSrvUav();
  if (m_srvDescriptorHandle.isNull())
  {
    logError("Failed to allocate SRV descriptor.");
    return;
  }

  D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
  srvDesc.Shader4ComponentMapping         = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  srvDesc.Format                          = m_format;
  srvDesc.ViewDimension                   = D3D12_SRV_DIMENSION_TEXTURE2D;
  srvDesc.Texture2D.MostDetailedMip       = 0;
  srvDesc.Texture2D.MipLevels             = 1;

  CD3D12Device::getDevice()->CreateShaderResourceView(getResource(), &srvDesc, m_srvDescriptorHandle.getCpuHandle());
}