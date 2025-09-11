module;
#include <d3d12.h>
#include <wrl.h>
export module Engine.Graphics.RHI.DX12.Pipeline.Shader;
import Engine.Foundation.CoreTypes;

namespace dx12
{
  export class CD3D12Shader
  {
  public:
    CD3D12Shader(const WString& filename, const D3D_SHADER_MACRO* defines, const String& entrypoint, const String& target);
    D3D12_SHADER_BYTECODE getByteCode() const;

  private:
    void compileShader(const WString& filename, const D3D_SHADER_MACRO* defines, const String& entrypoint, const String& target);

    Microsoft::WRL::ComPtr<ID3DBlob> m_blob = nullptr;
  };
}
