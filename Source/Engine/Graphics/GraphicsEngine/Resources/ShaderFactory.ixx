module;
#include <nvrhi/nvrhi.h>
#include <filesystem>
export module Engine.Graphics.ShaderFactory;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Blob;


export namespace gfx
{
  struct ShaderMacro
  {
    FString name;
    FString definition;

    ShaderMacro(const FString& _name, const FString& _definition)
      : name(_name),
        definition(_definition)
    {
    }
  };

  struct StaticShader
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

    core::CBlob* getBytecode(const char* fileName, const char* entryName);

    nvrhi::ShaderHandle createShader(
        const char* fileName,
        const char* entryName,
        const FVector<ShaderMacro>* pDefines,
        nvrhi::ShaderType shaderType);

    nvrhi::ShaderHandle createShader(
        const char* fileName,
        const char* entryName,
        const FVector<ShaderMacro>* pDefines,
        const nvrhi::ShaderDesc& desc);

    nvrhi::ShaderHandle createStaticShader(StaticShader shader, const FVector<ShaderMacro>* pDefines, const nvrhi::ShaderDesc& desc);

  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<FString, FUniquePtr<core::CBlob>> m_bytecodeCache;
    std::filesystem::path m_basePath;
  };
}