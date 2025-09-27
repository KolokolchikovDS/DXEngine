module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.GeometryPass;
import Engine.Graphics.GraphicsEngine.IRenderPass;
import Engine.Graphics.GraphicsEngine.ShaderFactory;
import Engine.Foundation.FileSystem;


void gfx::CGeometryPass::init(nvrhi::IDevice* device)
{
  m_rhiDevice = device;


  auto shaderParh = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_rhiDevice, shaderParh};

  m_vertexShader = shaderFactory.createShader("shaders.hlsl", "main_vs", nullptr, nvrhi::ShaderType::Vertex);
  m_pixelShader = shaderFactory.createShader("shaders.hlsl", "main_ps", nullptr, nvrhi::ShaderType::Pixel);
  
}

void gfx::CGeometryPass::resize(int32 width, int32 height)
{
}

void gfx::CGeometryPass::render(nvrhi::IFramebuffer* framebuffer)
{
}