module;
#include <nvrhi/nvrhi.h>
#include <ShaderMake/ShaderMake/ShaderBlob.h>
module Engine.Graphics.GraphicsEngine.ShaderFactory;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Blob;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;
import <filesystem>;

gfx::CShaderFactory::CShaderFactory(nvrhi::DeviceHandle device, const std::filesystem::path& basePath)
  : m_device(device),
    m_basePath(basePath)
{
}

efs::CBlob* gfx::CShaderFactory::getBytecode(const char* fileName, const char* entryName)
{
  if (!entryName)
    entryName = "main";

  FString adjustedName = fileName;

  if (entryName && strcmp(entryName, "main"))
    adjustedName += "_" + FString(entryName);

  std::filesystem::path shaderFilePath = m_basePath / (adjustedName + ".dxil");

  FUniquePtr<efs::CBlob> pData = efs::readFile(shaderFilePath);

  if (!pData)
  {
    logError("Couldn't read the binary file for shader from ", shaderFilePath.generic_string().c_str());
    return nullptr;
  }

  m_bytecodeCache.emplace(shaderFilePath.generic_string().c_str(), std::move(pData));
  return m_bytecodeCache.at(shaderFilePath.generic_string().c_str()).get();
}

nvrhi::ShaderHandle gfx::CShaderFactory::createShader(
    const char* fileName,
    const char* entryName,
    const FVector<SShaderMacro>* pDefines,
    nvrhi::ShaderType shaderType)
{
  return createShader(fileName, entryName, pDefines, nvrhi::ShaderDesc().setShaderType(shaderType));
}

nvrhi::ShaderHandle gfx::CShaderFactory::createShader(
    const char* fileName,
    const char* entryName,
    const FVector<SShaderMacro>* pDefines,
    const nvrhi::ShaderDesc& desc)
{
  auto pByteCode = getBytecode(fileName, entryName);

  if (!pByteCode)
    return nullptr;

  nvrhi::ShaderDesc descCopy = desc;
  descCopy.entryName         = entryName;
  if (descCopy.debugName.empty())
    descCopy.debugName = fileName;

  return createStaticShader(SStaticShader{pByteCode->data(), pByteCode->size()}, pDefines, descCopy);
}

nvrhi::ShaderHandle gfx::CShaderFactory::createStaticShader(
    SStaticShader shader,
    const FVector<SShaderMacro>* pDefines,
    const nvrhi::ShaderDesc& desc)
{
  if (!shader.pBytecode || !shader.size)
    return nullptr;

  FVector<ShaderMake::ShaderConstant> constants;
  if (pDefines)
    for (const SShaderMacro& define : *pDefines)
      constants.push_back(ShaderMake::ShaderConstant{define.name.c_str(), define.definition.c_str()});


  const void* permutationBytecode = nullptr;
  size_t permutationSize          = 0;
  if (!ShaderMake::FindPermutationInBlob(
      shader.pBytecode,
      shader.size,
      constants.data(),
      uint32_t(constants.size()),
      &permutationBytecode,
      &permutationSize))
  {
    const std::string message = ShaderMake::FormatShaderNotFoundMessage(
        shader.pBytecode,
        shader.size,
        constants.data(),
        uint32_t(constants.size()));

    logError(message.c_str());
    return nullptr;
  }

  return m_device->createShader(desc, permutationBytecode, permutationSize);
}