module;

export module Engine.Graphics.RHI.DX12.Utils;

#include "MathHelper.h"
#include "SceneComponent.h"


class D3D12Utils
{
    
public:
    static Microsoft::WRL::ComPtr<ID3D12Resource> CreateDefaultBuffer(ID3D12Device* device, ID3D12GraphicsCommandList* cmdList,
        const void* initData, UINT64 byteSize, Microsoft::WRL::ComPtr<ID3D12Resource>& uploadBuffer);

    static UINT CalcConstantBufferByteSize(UINT byteSize) { return (byteSize + 255) & ~255; }

    static Microsoft::WRL::ComPtr<ID3DBlob> LoadBinary(const std::string& filename);

    static Microsoft::WRL::ComPtr<ID3DBlob> CompileShader(
        const std::wstring& filename, const D3D_SHADER_MACRO* defines, const std::string& entrypoint, const std::string& target);
};




struct Light
{
    DirectX::XMFLOAT3 Strength = {0.5f, 0.5f, 0.5f};
    float FalloffStart = 1.0f;                          // point/spot light only
    DirectX::XMFLOAT3 Direction = {0.0f, -1.0f, 0.0f};  // directional/spot light only
    float FalloffEnd = 10.0f;                           // point/spot light only
    DirectX::XMFLOAT3 Position = {0.0f, 0.0f, 0.0f};    // point/spot light only
    float SpotPower = 64.0f;                            // spot light only
};

#define MaxLights 16

struct MaterialConstants
{
    DirectX::XMFLOAT4 DiffuseAlbedo = {1.0f, 1.0f, 1.0f, 1.0f};
    DirectX::XMFLOAT3 FresnelR0 = {0.01f, 0.01f, 0.01f};
    float Roughness = 0.25f;

    // Used in texture mapping.
    DirectX::XMFLOAT4X4 MatTransform = MathHelper::Identity4x4();
};

enum class ERenderLayer : std::uint8_t
{
    Opaque,
    Transparent,
    AlphaTested,
    Count,
    Mirror,
    Reflected,
    Shadow,
    GenerateTrees,
    GeometrySubdivide,
    TesselationInteger,
    TesselationFracOdd,
    TesselationFracEven,
    TesselationPow2,
    Skybox
};

