module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.GeometryPass;
import Engine.Graphics.GraphicsEngine.IRenderPass;
import Engine.Graphics.GraphicsEngine.ShaderFactory;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;


void gfx::CGeometryPass::init(nvrhi::IDevice* device)
{
  m_rhiDevice = device;
  
  auto shaderParh = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_rhiDevice, shaderParh};

  m_vertexShader = shaderFactory.createShader("base", "main_vs", nullptr, nvrhi::ShaderType::Vertex);
  m_pixelShader  = shaderFactory.createShader("base", "main_ps", nullptr, nvrhi::ShaderType::Pixel);

  if (m_vertexShader)
    logInfo("Created the main vertex shader.");
  else
    logInfo("Create the main vertex shader is Failed");

  if (m_pixelShader)
    logInfo("Created the main pixel shader.");
  else
    logInfo("Create the main pixel shader is Failed");
}

void gfx::CGeometryPass::resize(int32 width, int32 height)
{
}

void gfx::CGeometryPass::render(nvrhi::IFramebuffer* framebuffer)
{
}