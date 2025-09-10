module;
#include <d3d12.h>
#include <wrl.h>
export module Engine.Graphics.RHI.DX12.Utils;
import Engine.Foundation.CoreTypes;

namespace dx12
{
  export class CD3D12Utils
  {
  public:
    static Microsoft::WRL::ComPtr<ID3D12Resource> createDefaultBuffer(
        ID3D12Device* device,
        ID3D12GraphicsCommandList* cmdList,
        const void* initData,
        UINT64 byteSize,
        Microsoft::WRL::ComPtr<ID3D12Resource>& uploadBuffer);

    static UINT calcConstantBufferByteSize(UINT byteSize) { return (byteSize + 255) & ~255; }

    static Microsoft::WRL::ComPtr<ID3DBlob> loadBinary(const String& filename);

    static Microsoft::WRL::ComPtr<ID3DBlob> compileShader(
        const WString& filename,
        const D3D_SHADER_MACRO* defines,
        const String& entrypoint,
        const String& target);
  };
}