module;
#include <d3d12.h>
#include <wrl.h>

export module Engine.Graphics.RHI.DX12.Pipeline.Pso;
import <string>;

namespace dx12
{
  class CD3D12Pso
  {
  public:
    CD3D12Pso();
    void setRootSignature(const RootSignature* pRootSig);
    const RootSignature* getRootSignature() const;
    ID3D12PipelineState* getPso() noexcept;
    const ID3D12PipelineState* getPso() const noexcept;

  protected:
    Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pso = nullptr;
    const RootSignature* p_rootSignature              = nullptr;
  };

  class CD3D12GraphicPso : public CD3D12Pso
  {
    D3D12_GRAPHICS_PIPELINE_STATE_DESC mPsoDesc;

  public:
    CD3D12GraphicPso(const RootSignature* rootSignature);


    CD3D12GraphicPso(const CD3D12GraphicPso& rhs);
    CD3D12GraphicPso(CD3D12GraphicPso&& rhs) noexcept;
    CD3D12GraphicPso& operator=(const CD3D12GraphicPso& rhs);
    CD3D12GraphicPso& operator=(CD3D12GraphicPso&& rhs) noexcept;

    void SetRenderTargetBlendDesc(D3D12_RENDER_TARGET_BLEND_DESC& renderTargetBD, UINT slot = 0);
    void SetBlendState(const D3D12_BLEND_DESC& blendDesc);
    void SetRasterizerState(const D3D12_RASTERIZER_DESC& rasterizerDesc);
    void SetDepthStencilState(const D3D12_DEPTH_STENCIL_DESC& depthStencilDesc);
    void SetSampleMask(UINT sampleMask);
    void SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE topologyType);
    void SetDepthTargetFormat(DXGI_FORMAT dsvFormat, UINT msaaCount = 1, UINT msaaQuality = 0);
    void SetRenderTargetFormat(DXGI_FORMAT rtvFormat, DXGI_FORMAT dsvFormat, UINT msaaCount = 1, UINT msaaQuality = 0);
    void SetRenderTargetFormats(UINT numRTVs, const DXGI_FORMAT* rtvFormats, DXGI_FORMAT dsvFormat, UINT msaaCount = 1, UINT msaaQuality = 0);
    void SetPrimitiveRestart(D3D12_INDEX_BUFFER_STRIP_CUT_VALUE ibProps);
    void SetFillMode(D3D12_FILL_MODE fillMode);
    void SetCullMode(D3D12_CULL_MODE mode);
    void SetNumberRenderTargets(UINT num);
    void SetFrontCounterClockwise(bool state);
    void SetDepthFunc(D3D12_COMPARISON_FUNC func);
    void SetDepthEnable(bool state);
    void SetDepthWriteMask(D3D12_DEPTH_WRITE_MASK mask);

    inline void SetVertexShader(const D3D12_SHADER_BYTECODE& binary) { mPsoDesc.VS = binary; }
    inline void SetPixelShader(const D3D12_SHADER_BYTECODE& binary) { mPsoDesc.PS = binary; }
    inline void SetGeometryShader(const D3D12_SHADER_BYTECODE& binary) { mPsoDesc.GS = binary; }
    inline void SetHullShader(const D3D12_SHADER_BYTECODE& binary) { mPsoDesc.HS = binary; }
    inline void SetDomainShader(const D3D12_SHADER_BYTECODE& binary) { mPsoDesc.DS = binary; }
    void Finalize(std::wstring name, const InputLayout* inputLayouts);
  };

  class CD3D12ComputePso : public CD3D12Pso
  {
    D3D12_COMPUTE_PIPELINE_STATE_DESC mPsoDesc;

  public:
    CD3D12ComputePso(const RootSignature* rootSignature);
    void SetComputeShader(const D3D12_SHADER_BYTECODE& Binary) { mPsoDesc.CS = Binary; }
    void SetPipelineStateFlags(D3D12_PIPELINE_STATE_FLAGS flags);
    void Finalize(std::wstring name);
  };
}