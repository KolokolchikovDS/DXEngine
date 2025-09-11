module;
#include <d3d12.h>
#include <wrl.h>

export module Engine.Graphics.RHI.DX12.Pipeline.Pso;
import Engine.Graphics.RHI.DX12.Pipeline.RootSignature;
import Engine.Graphics.RHI.DX12.Pipeline.InputLayout;
import Engine.Foundation.CoreTypes;
import <string>;

namespace dx12
{
  class CD3D12Pso
  {
  public:
    explicit CD3D12Pso(const CD3D12RootSignature& rootSig);
    const CD3D12RootSignature& getRootSignature() const;
    ID3D12PipelineState* getPso() noexcept;
    const ID3D12PipelineState* getPso() const noexcept;

  protected:
    Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pso = nullptr;
    const CD3D12RootSignature& m_rootSignature;
  };

  export class CD3D12GraphicPso : public CD3D12Pso
  {
  public:
    explicit CD3D12GraphicPso(const CD3D12RootSignature& rootSig);
    
    CD3D12GraphicPso(const CD3D12GraphicPso& rhs) = default;
    CD3D12GraphicPso(CD3D12GraphicPso&& rhs) noexcept = default;

    void setRenderTargetBlendDesc(const D3D12_RENDER_TARGET_BLEND_DESC& renderTarget, UINT slot = 0);
    void setBlendState(const D3D12_BLEND_DESC& blendDesc);
    void setRasterizerState(const D3D12_RASTERIZER_DESC& rasterizerDesc);
    void setDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& depthStencilDesc);
    void setSampleMask(UINT sampleMask);
    void setPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE topologyType);
    void setDepthTargetFormat(DXGI_FORMAT dsvFormat, UINT msaaCount = 1, UINT msaaQuality = 0);
    void setRenderTargetFormat(DXGI_FORMAT rtvFormat, DXGI_FORMAT dsvFormat, UINT msaaCount = 1, UINT msaaQuality = 0);
    void setRenderTargetFormats(UINT numRTVs, const DXGI_FORMAT* rtvFormats, DXGI_FORMAT dsvFormat, UINT msaaCount = 1, UINT msaaQuality = 0);
    void setPrimitiveRestart(D3D12_INDEX_BUFFER_STRIP_CUT_VALUE ibProps);
    void setFillMode(D3D12_FILL_MODE fillMode);
    void setCullMode(D3D12_CULL_MODE mode);
    void setNumberRenderTargets(UINT num);
    void setFrontCounterClockwise(bool state);
    void setDepthFunc(D3D12_COMPARISON_FUNC func);
    void setDepthEnable(bool state);
    void setDepthWriteMask(D3D12_DEPTH_WRITE_MASK mask);

    inline void setVertexShader(const D3D12_SHADER_BYTECODE& binary) { m_psoDesc.VS = binary; }
    inline void setPixelShader(const D3D12_SHADER_BYTECODE& binary) { m_psoDesc.PS = binary; }
    inline void setGeometryShader(const D3D12_SHADER_BYTECODE& binary) { m_psoDesc.GS = binary; }
    inline void setHullShader(const D3D12_SHADER_BYTECODE& binary) { m_psoDesc.HS = binary; }
    inline void setDomainShader(const D3D12_SHADER_BYTECODE& binary) { m_psoDesc.DS = binary; }
    void finalize(const WString& name, const CD3D12InputLayout& inputLayouts);

  private:
    D3D12_GRAPHICS_PIPELINE_STATE_DESC m_psoDesc;
  };

  export class CD3D12ComputePso : public CD3D12Pso
  {
  public:
    CD3D12ComputePso(const CD3D12RootSignature& rootSig);
    void setComputeShader(const D3D12_SHADER_BYTECODE& Binary) { m_psoDesc.CS = Binary; }
    void setPipelineStateFlags(D3D12_PIPELINE_STATE_FLAGS flags);
    void finalize(const WString& name);

  private:
    D3D12_COMPUTE_PIPELINE_STATE_DESC m_psoDesc;
  };
}