module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
module Engine.Graphics.GeometryPass;

import Engine.Graphics.Core.Constants;
import Engine.Graphics.Core.Types;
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
  {
    logError("CGeometryPass::init - create shader failed");
    return false;
  }

  if (!createInputLayout())
  {
    logError("CGeometryPass::init - create input layout failed");
    return false;
  }

  if (!createBindingLayout())
  {
    logError("CGeometryPass::init - create binding layout failed");
    return false;
  }

  if (!createGraphicPipeline(fbInfo))
  {
    logError("CGeometryPass::init - create PSO failed");
    return false;
  }

  if (!createFrameConstantBuffer())
  {
    logError("CGeometryPass::init - create frame constant buffer failed");
    return false;
  }

  return true;
}

void gfx::CGeometryPass::resize()
{
  m_graphicsPipeline = nullptr;
}

void gfx::CGeometryPass::execute(SRenderResources resources, SRenderFrameContext context)
{
  if (!m_graphicsPipeline)
    createGraphicPipeline(resources.pFrameBuffer->getFramebufferInfo()); // TODO: need async PSO creating

  m_commandList->open();

  SGpuFrameConstants gpuFrameConstants{
      .view = context.frameConstants.view,
      .proj = context.frameConstants.proj,
      .viewProj = context.frameConstants.viewProj};

  m_commandList->writeBuffer(m_frameConstantBuffer, &gpuFrameConstants, sizeof(SGpuFrameConstants));

  nvrhi::utils::ClearColorAttachment(m_commandList, resources.pFrameBuffer, 0, nvrhi::Color(1.0f));
  nvrhi::utils::ClearDepthStencilAttachment(m_commandList, resources.pFrameBuffer, 1, 0);

  nvrhi::VertexBufferBinding vbBinding;
  vbBinding.buffer = resources.vertexBuffer;
  vbBinding.slot   = 0;
  vbBinding.offset = 0;

  nvrhi::IndexBufferBinding ibBinding;
  ibBinding.buffer = resources.indexBuffer;
  ibBinding.format = c_indexBufferFormat;
  ibBinding.offset = 0;

  auto bindingSetDesc = nvrhi::BindingSetDesc() // TODO: need create once in init stage
                        .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_frameConstantBuffer))
                        .addItem(nvrhi::BindingSetItem::PushConstants(1, sizeof(SPushConstants)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.instanceDataBuffer))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, resources.instanceIndexesBuffer));

  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::GraphicsState state;
  state.pipeline    = m_graphicsPipeline;
  state.framebuffer = resources.pFrameBuffer;
  state.addVertexBuffer(vbBinding);
  state.indexBuffer = ibBinding;
  state.addBindingSet(bindingSet);
  state.viewport.addViewportAndScissorRect(resources.pFrameBuffer->getFramebufferInfo().getViewport());
  m_commandList->setGraphicsState(state);

  SPushConstants pushConstants;
  for (const auto& batch : context.batches)
  {
  
    pushConstants.perInstanceOffset = batch.firstInstance;
    m_commandList->setPushConstants(&pushConstants, sizeof(SPushConstants));
    pushConstants.colorIndex = (pushConstants.colorIndex  + 1) % 5;

    
    nvrhi::DrawArguments args;
    args.startVertexLocation   = batch.info.vertexStart;
    args.startIndexLocation    = batch.info.indexStart;
    args.vertexCount           = batch.info.indexCount;
    args.instanceCount         = batch.numInstances;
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
                    .addItem(nvrhi::BindingLayoutItem::VolatileConstantBuffer(0)) // per frame render data
                    .addItem(nvrhi::BindingLayoutItem::PushConstants(1, sizeof(SPushConstants))) 
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)) // Instance Buffer
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1)); // Instance Indexes Buffer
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

bool gfx::CGeometryPass::createFrameConstantBuffer() // TODO: move into a separate class
{
  const auto frameBufferDesc = nvrhi::BufferDesc{}
                               .setIsConstantBuffer(true)
                               .setIsVolatile(true)
                               .setDebugName("FrameConstantBuffer")
                               .setByteSize(sizeof(SGpuFrameConstants))
                               .setMaxVersions(3)
                               .enableAutomaticStateTracking(nvrhi::ResourceStates::ConstantBuffer);

  m_frameConstantBuffer = m_device->createBuffer(frameBufferDesc);
  return m_frameConstantBuffer != nullptr;
}