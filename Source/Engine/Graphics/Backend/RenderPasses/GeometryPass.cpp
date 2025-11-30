module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
module Engine.Graphics.GeometryPass;

import Engine.Graphics.Core.Constants;
import Engine.Graphics.ShaderFactory;
import Engine.Graphics.Utils;

import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;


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


bool gfx::CGeometryPass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo)
{
  m_device      = device;
  m_commandList = m_device->createCommandList();

  if (!createShaders())
    return false;

  if (!createInputLayout())
    return false;

  if (!createBindingLayout())
    return false;

  if (!createGraphicPipeline(fbInfo))
    return false;

  if (!createFrameConstantBuffer())
    return false;

  return true;
}

void gfx::CGeometryPass::resize()
{
  m_graphicsPipeline = nullptr;
}

void gfx::CGeometryPass::execute(nvrhi::IFramebuffer& framebuffer, SMeshBuffers buffers, const FVector<core::SRenderItem>& items)
{
  if (!m_graphicsPipeline)
    createGraphicPipeline(framebuffer.getFramebufferInfo()); // TODO: need async PSO creating

  m_commandList->open();

  nvrhi::utils::ClearColorAttachment(m_commandList, &framebuffer, 0, nvrhi::Color(0.5f));

  nvrhi::VertexBufferBinding  vbBinding;
  vbBinding.buffer = buffers.vertexBuffer;
  vbBinding.slot = 0;
  vbBinding.offset = 0;

  nvrhi::IndexBufferBinding ibBinding;
  ibBinding.buffer  = buffers.indexBuffer;
  ibBinding.format = c_indexBufferFormat;
  ibBinding.offset = 0;
  
  nvrhi::GraphicsState state;
  state.pipeline    = m_graphicsPipeline;
  state.framebuffer = &framebuffer;
  state.addVertexBuffer(vbBinding);
  state.indexBuffer = ibBinding;
  state.viewport.addViewportAndScissorRect(framebuffer.getFramebufferInfo().getViewport());
  m_commandList->setGraphicsState(state);
  
  for (const auto& item : items)
  {
    nvrhi::DrawArguments args;
    args.startVertexLocation = item.vertexStart;
    args.startIndexLocation  = item.indexStart;
    args.vertexCount         = item.indexCount;
    m_commandList->drawIndexed(args);
  }
  
  m_commandList->close();
  m_device->executeCommandList(m_commandList);
}

bool gfx::CGeometryPass::createShaders()
{
  std::string_view shaderName = "geometry";

  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  m_vertexShader = shaderFactory.createShader(shaderName.data(), "VSMain", nullptr, nvrhi::ShaderType::Vertex);
  m_pixelShader  = shaderFactory.createShader(shaderName.data(), "PSMain", nullptr, nvrhi::ShaderType::Pixel);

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
      createVertexAttributeDesc(core::EVertexAttribute::Position, "POSITION", 0),
      createVertexAttributeDesc(core::EVertexAttribute::Normal, "NORMAL", 0),
      createVertexAttributeDesc(core::EVertexAttribute::Tangent, "TANGENT", 0),
      createVertexAttributeDesc(core::EVertexAttribute::TexCoord, "TEXCOORD", 0),
  };

  m_inputLayout = m_device->createInputLayout(attributes, static_cast<uint32>(std::size(attributes)), nullptr);
  return m_inputLayout != nullptr;
}

bool gfx::CGeometryPass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
                    .setVisibility(nvrhi::ShaderType::Vertex | nvrhi::ShaderType::Pixel)
                    .addItem(nvrhi::BindingLayoutItem::VolatileConstantBuffer(0))
                    .addItem(nvrhi::BindingLayoutItem::VolatileConstantBuffer(1));

  m_bindingLayout = m_device->createBindingLayout(layoutDesc);
  return m_bindingLayout != nullptr;
}

bool gfx::CGeometryPass::createGraphicPipeline(const nvrhi::FramebufferInfo& fbInfo)
{
  auto psoDesc = nvrhi::GraphicsPipelineDesc{}
                 .setInputLayout(m_inputLayout)
                 .setVertexShader(m_vertexShader)
                 .setPixelShader(m_pixelShader)
                 .addBindingLayout(m_bindingLayout)
                 .setPrimType(nvrhi::PrimitiveType::TriangleList);

  m_graphicsPipeline = m_device->createGraphicsPipeline(psoDesc, fbInfo);
  return m_graphicsPipeline != nullptr;
}

bool gfx::CGeometryPass::createFrameConstantBuffer()
{
  int32 numFrameMatrices = 3;

  auto frameBufferDesc = nvrhi::BufferDesc{}
                         .setIsConstantBuffer(true)
                         .setIsVolatile(true)
                         .setDebugName("Frame Buffer")
                         .setByteSize(sizeof(Matrix::value_type) * numFrameMatrices);

  m_frameConstantBuffer = m_device->createBuffer(frameBufferDesc);
  return m_frameConstantBuffer != nullptr;
}