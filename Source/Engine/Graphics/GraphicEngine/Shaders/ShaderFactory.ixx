module;
#include <nvrhi/nvrhi.h>
#include <filesystem>
export module Engine.Graphics.GraphicsEngine.ShaderFactory;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Blob;


export namespace gfx
{
  struct SShaderMacro
  {
    FString name;
    FString definition;

    SShaderMacro(const FString& _name, const FString& _definition)
      : name(_name),
        definition(_definition)
    {
    }
  };

  struct SStaticShader
  {
    void const* pBytecode = nullptr;
    size_t size           = 0;
  };
  
  class CShaderFactory
  {
  public:
    CShaderFactory(
        nvrhi::DeviceHandle device,
        const std::filesystem::path& basePath);

    efs::CBlob* getBytecode(const char* fileName, const char* entryName);

    nvrhi::ShaderHandle createShader(
        const char* fileName,
        const char* entryName,
        const FVector<SShaderMacro>* pDefines,
        nvrhi::ShaderType shaderType);

    nvrhi::ShaderHandle createShader(
        const char* fileName,
        const char* entryName,
        const FVector<SShaderMacro>* pDefines,
        const nvrhi::ShaderDesc& desc);

    nvrhi::ShaderHandle createStaticShader(SStaticShader shader, const FVector<SShaderMacro>* pDefines, const nvrhi::ShaderDesc& desc);

  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<FString, FUniquePtr<efs::CBlob>> m_bytecodeCache;
    std::filesystem::path m_basePath;
  };
}