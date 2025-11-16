module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
module Engine.Graphics.GraphicsEngine.GeometryPass;
import Engine.Graphics.GraphicsEngine.IRenderPass;
import Engine.Graphics.GraphicsEngine.ShaderFactory;
import Engine.Graphics.GraphicsEngine.Utils;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;
import Engine.Foundation.AssetTypes;


namespace
{
  bool checkShaderHandle(nvrhi::ShaderHandle handle, std::string_view shaderName)
  {
    if (handle)
    {
      logInfo("Created shader with name: ", shaderName.data());
      return true;
    }
    logError("Failed to create shader with name: ", shaderName.data());
    return false;
  }
}


bool gfx::CGeometryPass::init(nvrhi::IDevice* device)
{
  m_device = device;
  m_commandList = m_device->createCommandList();
  
  if (!createShaders())
    return false;

  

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

    m_pipeline = m_device->createGraphicsPipeline(psoDesc, framebuffer->getFramebufferInfo());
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
  m_device->executeCommandList(m_commandList);
}

bool gfx::CGeometryPass::createShaders()
{
  std::string_view shaderName = "base";

  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  m_vertexShader = shaderFactory.createShader(shaderName.data(), "main_vs", nullptr, nvrhi::ShaderType::Vertex);
  m_pixelShader  = shaderFactory.createShader(shaderName.data(), "main_ps", nullptr, nvrhi::ShaderType::Pixel);

  if (!checkShaderHandle(m_vertexShader, shaderName))
    return false;
  if (!checkShaderHandle(m_pixelShader, shaderName))
    return false;
  return true;
}

bool gfx::CGeometryPass::createInputLayout()
{
  nvrhi::VertexAttributeDesc attributes[] =
  {
      createVertexAttributeDesc(EVertexAttribute::Position, "POS", 0),
      createVertexAttributeDesc(EVertexAttribute::Normal, "NORMAL", 0),
      createVertexAttributeDesc(EVertexAttribute::Tangent, "TANGENT", 0),
      createVertexAttributeDesc(EVertexAttribute::TexCoord, "TEXCOORD", 0),
  };

  m_inputLayout = m_device->createInputLayout(attributes, std::size(attributes), nullptr);

  return true;
}