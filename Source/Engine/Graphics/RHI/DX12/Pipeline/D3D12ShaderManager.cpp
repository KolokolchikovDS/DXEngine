module;
#include <wrl.h>
#include <d3dcompiler.h>
module Engine.Graphics.RHI.DX12.Pipeline.ShaderManager;
import Engine.Graphics.RHI.DX12.Pipeline.Shader;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

static constexpr D3D_SHADER_MACRO g_fogDefines[]       = {"FOG", "1", NULL, NULL};
static constexpr D3D_SHADER_MACRO g_alphaTestDefines[] = {"FOG", "1", "ALPHA_TEST", "1", NULL, NULL};
static constexpr D3D_SHADER_MACRO g_waveDefines[]      = {"DISPLACEMENT_MAP", "1", NULL, NULL};

dx12::CD3D12ShaderManager::CD3D12ShaderManager()
{
  buildShaders();
}

dx12::CD3D12ShaderManager::~CD3D12ShaderManager() = default;

const dx12::CD3D12Shader* dx12::CD3D12ShaderManager::getVertexShader(const String& name) const
{
  if (checkContains(m_vertexShaders, name))
    return m_vertexShaders.at(name).get();
  return nullptr;
}

const dx12::CD3D12Shader* dx12::CD3D12ShaderManager::getPixelShader(const String& name) const
{
  if (checkContains(m_pixelShaders, name))
    return m_pixelShaders.at(name).get();
  return nullptr;
}

const dx12::CD3D12Shader* dx12::CD3D12ShaderManager::getComputeShader(const String& name) const
{
  if (checkContains(m_computeShaders, name))
    return m_computeShaders.at(name).get();
  return nullptr;
}

const dx12::CD3D12Shader* dx12::CD3D12ShaderManager::getGeometryShader(const String& name) const
{
  if (checkContains(m_geometryShaders, name))
    return m_geometryShaders.at(name).get();
  return nullptr;
}

const dx12::CD3D12Shader* dx12::CD3D12ShaderManager::getHullShader(const String& name) const
{
  if (checkContains(m_hullShaders, name))
    return m_hullShaders.at(name).get();
  return nullptr;
}

const dx12::CD3D12Shader* dx12::CD3D12ShaderManager::getDomainShader(const String& name) const
{
  if (checkContains(m_domainShaders, name))
    return m_domainShaders.at(name).get();
  return nullptr;
}

void dx12::CD3D12ShaderManager::buildShaders()
{
  buildVertexShaders();
  buildPixelShaders();
  buildComputeShaders();
  buildGeometryShaders();
  buildHullShaders();
  buildDomainShaders();
}

void dx12::CD3D12ShaderManager::buildVertexShaders()
{
  m_vertexShaders["standard"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Default.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["treeSprite"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"ThreeSprite.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["geometrySubdivide"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"GeometrySubdivide.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["waves"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Default.hlsl", g_waveDefines, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["composite"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Composite.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["tess"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTri.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["tessFracOdd"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriFracOdd.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["tessFracEven"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriFracEven.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["tessPow"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriPow.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
  m_vertexShaders["sky"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Sky.hlsl", nullptr, m_vsEntryPoint, m_vsTarget);
}

void dx12::CD3D12ShaderManager::buildPixelShaders()
{
  m_pixelShaders["opaque"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Default.hlsl", nullptr, m_psEntryPoint, m_psTarget);
  m_pixelShaders["alphaTested"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Default.hlsl", g_alphaTestDefines, m_psEntryPoint, m_psTarget);
  m_pixelShaders["treeSprite"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"ThreeSprite.hlsl", g_alphaTestDefines, m_psEntryPoint, m_psTarget);
  m_pixelShaders["geometrySubdivide"] = std::make_unique<CD3D12Shader>(
      m_shadersFolderPath + WString{L"GeometrySubdivide.hlsl"},
      g_fogDefines,
      m_psEntryPoint,
      m_psTarget);
  m_pixelShaders["composite"]    = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Composite.hlsl", nullptr, m_psEntryPoint, m_psTarget);
  m_pixelShaders["tess"]         = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTri.hlsl", nullptr, m_psEntryPoint, m_psTarget);
  m_pixelShaders["tessFracOdd"]  = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriFracOdd.hlsl", nullptr, m_psEntryPoint, m_psTarget);
  m_pixelShaders["tessFracEven"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriFracEven.hlsl", nullptr, m_psEntryPoint, m_psTarget);
  m_pixelShaders["tessPow"]      = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriPow.hlsl", nullptr, m_psEntryPoint, m_psTarget);
  m_pixelShaders["sky"]          = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Sky.hlsl", nullptr, m_psEntryPoint, m_psTarget);
}

void dx12::CD3D12ShaderManager::buildComputeShaders()
{
  m_computeShaders["horzBlur"]      = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Blur.hlsl", nullptr, "HorzBlurCS", m_csTarget);
  m_computeShaders["vertBlur"]      = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Blur.hlsl", nullptr, "VertBlurCS", m_csTarget);
  m_computeShaders["horzBilateral"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"BilateralFilter.hlsl", nullptr, "HorzBilateralCS", m_csTarget);
  m_computeShaders["vertBilateral"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"BilateralFilter.hlsl", nullptr, "VertBilateralCS", m_csTarget);
  m_computeShaders["wavesUpdate"]   = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"WaveSim.hlsl", nullptr, "UpdateWavesCS", m_csTarget);
  m_computeShaders["wavesDisturb"]  = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"WaveSim.hlsl", nullptr, "DisturbWavesCS", m_csTarget);
  m_computeShaders["sobel"]         = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"Sobel.hlsl", nullptr, "SobelCS", m_csTarget);
}

void dx12::CD3D12ShaderManager::buildGeometryShaders()
{
  m_geometryShaders["treeSprite"]        = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"ThreeSprite.hlsl", nullptr, m_gsEntryPoint, m_gsTarget);
  m_geometryShaders["geometrySubdivide"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"GeometrySubdivide.hlsl", nullptr, m_gsEntryPoint, m_gsTarget);
}

void dx12::CD3D12ShaderManager::buildHullShaders()
{
  m_hullShaders["tess"]         = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTri.hlsl", nullptr, m_hsEntryPoint, m_hsTarget);
  m_hullShaders["tessFracOdd"]  = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriFracOdd.hlsl", nullptr, m_hsEntryPoint, m_hsTarget);
  m_hullShaders["tessFracEven"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriFracEven.hlsl", nullptr, m_hsEntryPoint, m_hsTarget);
  m_hullShaders["tessPow"]      = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriPow.hlsl", nullptr, m_hsEntryPoint, m_hsTarget);
}

void dx12::CD3D12ShaderManager::buildDomainShaders()
{
  m_domainShaders["tess"]         = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTri.hlsl", nullptr, m_dsEntryPoint, m_dsTarget);
  m_domainShaders["tessFracOdd"]  = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriFracOdd.hlsl", nullptr, m_dsEntryPoint, m_dsTarget);
  m_domainShaders["tessFracEven"] = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriFracEven.hlsl", nullptr, m_dsEntryPoint, m_dsTarget);
  m_domainShaders["tessPow"]      = std::make_unique<CD3D12Shader>(m_shadersFolderPath + L"TessellationTriPow.hlsl", nullptr, m_dsEntryPoint, m_dsTarget);
}

bool dx12::CD3D12ShaderManager::checkContains(const HashMap<String, std::unique_ptr<CD3D12Shader>>& map, const String& name) const
{
  if (map.contains(name))
    return true;
  logError("Shader ", name, " Is not in container");
  return false;
}