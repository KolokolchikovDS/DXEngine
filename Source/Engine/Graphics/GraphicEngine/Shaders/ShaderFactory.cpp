module;
#include <nvrhi/nvrhi.h>
#include <ShaderMake/ShaderMake/ShaderBlob.h>
module Engine.Graphics.GraphicsEngine.ShaderFactory;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Blob;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;
import <filesystem>;


namespace
{
  FString makeOutputStem(const char* fileName, const char* entryName)
  {
    const char* e = entryName ? entryName : "main";
    if (std::strcmp(e, "main") == 0)
      return FString(fileName);
    FString out(fileName);
    out += "_";
    out += e;
    return out;
  }

  bool buildSortedConstants(
      const FVector<gfx::SShaderMacro>* pDefines,
      FVector<ShaderMake::ShaderConstant>& out)
  {
    if (!pDefines || pDefines->empty())
      return false;
    
    out.reserve(pDefines->size());
    for (const auto& d : *pDefines)
      out.push_back(ShaderMake::ShaderConstant{d.name.c_str(), d.definition.c_str()});
    std::sort(
        out.begin(),
        out.end(),
        [](const auto& a, const auto& b) { return std::strcmp(a.name, b.name) < 0; });
    return true;
  }
}

gfx::CShaderFactory::CShaderFactory(nvrhi::DeviceHandle device, const std::filesystem::path& basePath)
  : m_device(device),
    m_basePath(basePath)
{
}

efs::CBlob* gfx::CShaderFactory::getBytecode(const char* fileName, const char* entryName)
{
  if (!entryName)
    entryName = "main";

  const auto stem     = makeOutputStem(fileName, entryName);
  const auto fullPath = m_basePath / (std::string(stem.c_str()) + ".dxil");

  const auto key = FString{fullPath.generic_string()};

  if (m_bytecodeCache.contains(key))
    return m_bytecodeCache.at(key).get();

  FUniquePtr<efs::CBlob> pData = efs::readFile(fullPath);
  if (!pData)
  {
    logError("Couldn't read shader binary: ", key.c_str());
    return nullptr;
  }

  auto [it, inserted] = m_bytecodeCache.emplace(key.c_str(), std::move(pData));
  return it->second.get();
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
  descCopy.entryName         = entryName ? entryName : "main";
  if (descCopy.debugName.empty())
    descCopy.debugName = fileName;

  return createStaticShader(SStaticShader{pByteCode->data(), pByteCode->size()}, pDefines, descCopy);
}

nvrhi::ShaderHandle gfx::CShaderFactory::createStaticShader(
    SStaticShader shader,
    const FVector<SShaderMacro>* pDefines,
    const nvrhi::ShaderDesc& desc)
{
  if (!shader.pBytecode || shader.size == 0)
    return nullptr;

  FVector<ShaderMake::ShaderConstant> constants;
  if (!buildSortedConstants(pDefines, constants))
    return nullptr;

  const void* permutationBytecode = nullptr;
  size_t permutationSize          = 0;

  const auto found =
      ShaderMake::FindPermutationInBlob(
          shader.pBytecode,
          shader.size,
          constants.data(),
          static_cast<uint32_t>(constants.size()),
          &permutationBytecode,
          &permutationSize);

  if (!found)
    if (constants.empty())
    {
      permutationBytecode = shader.pBytecode;
      permutationSize     = shader.size;
    }
    else
    {
      const auto message = ShaderMake::FormatShaderNotFoundMessage(
          shader.pBytecode,
          shader.size,
          constants.data(),
          static_cast<uint32_t>(constants.size()));

      logError(message.c_str());
      return nullptr;
    }
  
  return m_device->createShader(desc, permutationBytecode, permutationSize);
}