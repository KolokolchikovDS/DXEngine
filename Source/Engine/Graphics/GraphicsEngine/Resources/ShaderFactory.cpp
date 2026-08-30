module;
#include <nvrhi/nvrhi.h>
#include <ShaderMake/ShaderMake/ShaderBlob.h>
#include <filesystem>
module Engine.Graphics.ShaderFactory;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Blob;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;


namespace
{
  FString makeOutputStem(const char* fileName, const char* entryName)
  {
    const char* entry = entryName ? entryName : "main";
    if (std::strcmp(entry, "main") == 0)
      return FString(fileName);
    FString out(fileName);
    out += "_";
    out += entry;
    return out;
  }

  void buildSortedConstants(
      const FVector<gfx::ShaderMacro>* pDefines,
      FVector<ShaderMake::ShaderConstant>& out)
  {
    if (!pDefines || pDefines->empty())
      return;
    
    out.reserve(pDefines->size());
    for (const auto& define : *pDefines)
      out.push_back(ShaderMake::ShaderConstant{define.name.c_str(), define.definition.c_str()});
    std::sort(
        out.begin(),
        out.end(),
        [](const auto& lhs, const auto& rhs) { return std::strcmp(lhs.name, rhs.name) < 0; });
  }
}

gfx::CShaderFactory::CShaderFactory(nvrhi::DeviceHandle device, const std::filesystem::path& basePath)
  : m_device(device),
    m_basePath(basePath)
{
}

core::CBlob* gfx::CShaderFactory::getBytecode(const char* fileName, const char* entryName)
{
  if (!entryName)
    entryName = "main";

  const auto stem     = makeOutputStem(fileName, entryName);
  const auto fullPath = m_basePath / (std::string(stem.c_str()) + ".dxil");

  const auto key = FString{fullPath.generic_string()};

  if (m_bytecodeCache.contains(key))
    return m_bytecodeCache.at(key).get();

  FUniquePtr<core::CBlob> pData = core::readFile(fullPath);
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
    const FVector<ShaderMacro>* pDefines,
    nvrhi::ShaderType shaderType)
{
  return createShader(fileName, entryName, pDefines, nvrhi::ShaderDesc().setShaderType(shaderType));
}

nvrhi::ShaderHandle gfx::CShaderFactory::createShader(
    const char* fileName,
    const char* entryName,
    const FVector<ShaderMacro>* pDefines,
    const nvrhi::ShaderDesc& desc)
{
  auto pByteCode = getBytecode(fileName, entryName);
  if (!pByteCode)
    return nullptr;

  nvrhi::ShaderDesc descCopy = desc;
  descCopy.entryName         = entryName ? entryName : "main";
  if (descCopy.debugName.empty())
    descCopy.debugName = fileName;

  return createStaticShader(StaticShader{pByteCode->data(), pByteCode->size()}, pDefines, descCopy);
}

nvrhi::ShaderHandle gfx::CShaderFactory::createStaticShader(
    StaticShader shader,
    const FVector<ShaderMacro>* pDefines,
    const nvrhi::ShaderDesc& desc)
{
  if (!shader.pBytecode || shader.size == 0)
    return nullptr;

  FVector<ShaderMake::ShaderConstant> constants;
  buildSortedConstants(pDefines, constants);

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