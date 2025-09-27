module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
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

  m_commandList = m_rhiDevice->createCommandList();

  return true;
}

void gfx::CGeometryPass::resize()
{
  m_pipeline = nullptr;
}

void gfx::CGeometryPass::render(nvrhi::IFramebuffer* framebuffer)
{
  if (!m_pipeline)
  {
    nvrhi::GraphicsPipelineDesc psoDesc;
    psoDesc.VS                                            = m_vertexShader;
    psoDesc.PS                                            = m_pixelShader;
    psoDesc.primType                                      = nvrhi::PrimitiveType::TriangleList;
    psoDesc.renderState.depthStencilState.depthTestEnable = false;

    m_pipeline = m_rhiDevice->createGraphicsPipeline(psoDesc, framebuffer->getFramebufferInfo());
  }

  m_commandList->open();

  nvrhi::utils::ClearColorAttachment(m_commandList, framebuffer, 0, nvrhi::Color(0.f));

  nvrhi::GraphicsState state;
  state.pipeline    = m_pipeline;
  state.framebuffer = framebuffer;
  state.viewport.addViewportAndScissorRect(framebuffer->getFramebufferInfo().getViewport());

  m_commandList->setGraphicsState(state);

  nvrhi::DrawArguments args;
  args.vertexCount = 3;
  m_commandList->draw(args);

  m_commandList->close();
  m_rhiDevice->executeCommandList(m_commandList);
}