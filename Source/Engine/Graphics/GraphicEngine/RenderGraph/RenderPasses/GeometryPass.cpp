module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.GeometryPass;
import Engine.Graphics.GraphicsEngine.IRenderPass;
import Engine.Graphics.GraphicsEngine.ShaderFactory;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;


bool gfx::CGeometryPass::init(nvrhi::IDevice* device)
{
  m_rhiDevice = device;
  
  std::string_view shaderName = "base";

  auto shaderParh = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_rhiDevice, shaderParh};

  m_vertexShader = shaderFactory.createShader(shaderName.data(), "main_vs", nullptr, nvrhi::ShaderType::Vertex);
  m_pixelShader  = shaderFactory.createShader(shaderName.data(), "main_ps", nullptr, nvrhi::ShaderType::Pixel);

  if (m_vertexShader)
    logInfo("Created vertex shader with name: ", shaderName.data());
  else
  {
    logError("Failed to create vertex shader with name: ", shaderName.data());
    return false;
  }

  if (m_pixelShader)
    logInfo("Created pixel shader with name: ", shaderName.data());
  else
  {
    logError("Failed to create pixel shader with name: ", shaderName.data());
    return false;
  }
  
  return true;
}

void gfx::CGeometryPass::resize(int32, int32)
{
}

void gfx::CGeometryPass::render(nvrhi::IFramebuffer* framebuffer)
{
}