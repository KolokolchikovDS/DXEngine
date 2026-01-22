module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
module Engine.Graphics.DebugDrawPass;

import Engine.Graphics.Resources.ShaderFactory;
import Engine.Graphics.Utils;
import Engine.Graphics.Core.Types;
import Engine.Graphics.MeshletBuffer;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;


bool gfx::CDebugDrawPass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo, const CGpuBuffersManager& buffManager)
{
  m_device         = device;
  m_buffersManager = &buffManager; // Сохраняем указатель на менеджер буферов

  if (!createShaders())
  {
    logError("CDebugDrawPass::init - create shader failed");
    return false;
  }

  if (!createBindingLayout())
  {
    logError("CDebugDrawPass::init - createBindingLayout failed");
    return false;
  }

  if (!createPipeline(fbInfo))
  {
    logError("CDebugDrawPass::init - createGraphicPipeline failed");
    return false;
  }

  if (!createFrameConstantBuffer())
  {
    logError("CDebugDrawPass::init - create frame constant buffer failed");
    return false;
  }

  return true;
}

void gfx::CDebugDrawPass::resize()
{
  m_pipeline = nullptr;
}

void gfx::CDebugDrawPass::execute(nvrhi::CommandListHandle cmdList, const SRenderResources& resources, const SRenderFrameContext& context)
{
  if (!m_pipeline)
    createPipeline(resources.pFrameBuffer->getFramebufferInfo());

  SGpuFrameConstants gpuFrameConstants{};
  gpuFrameConstants.view     = context.frameConstants.view;
  gpuFrameConstants.proj     = context.frameConstants.proj;
  gpuFrameConstants.viewProj = context.frameConstants.viewProj;
  gpuFrameConstants.frustum  = context.frameConstants.frustum;

  cmdList->writeBuffer(m_frameConstantBuffer, &gpuFrameConstants, sizeof(SGpuFrameConstants));

  nvrhi::utils::ClearColorAttachment(cmdList, resources.pFrameBuffer, 0, nvrhi::Color(1.0f));
  nvrhi::utils::ClearDepthStencilAttachment(cmdList, resources.pFrameBuffer, 1, 0);

  const auto& meshletBuffer = m_buffersManager->meshletBuffer();
  auto bindingSetDesc       = nvrhi::BindingSetDesc()
                        .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_frameConstantBuffer))
                        .addItem(nvrhi::BindingSetItem::PushConstants(1, sizeof(SInstancedMeshletPushConstants)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.instanceDataBuffer))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, meshletBuffer.lodsBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, meshletBuffer.verticesBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, meshletBuffer.meshletsBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(4, meshletBuffer.meshletBoundsBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(5, meshletBuffer.meshletVerticesBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(6, meshletBuffer.meshletTrianglesBuffer()));

  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::MeshletState state;
  state.pipeline    = m_pipeline;
  state.framebuffer = resources.pFrameBuffer;
  state.addBindingSet(bindingSet);
  state.viewport.addViewportAndScissorRect(resources.pFrameBuffer->getFramebufferInfo().getViewport());

  cmdList->setMeshletState(state);

  SInstancedMeshletPushConstants pushConstants{};

  for (const auto& batch : context.batches)
  {
    pushConstants.lodsOffset      = batch.meshletRenderItem.lodsOffset;
    pushConstants.lodsCount       = batch.meshletRenderItem.lodsCount;
    pushConstants.instanceOffset  = batch.instanceOffset;
    pushConstants.instanceCount   = batch.instanceCount;
    pushConstants.meshBounds      = batch.meshletRenderItem.meshBounds.sphere;
    pushConstants.maxMeshletCount = batch.meshletRenderItem.maxMeshletCount;

    cmdList->setPushConstants(&pushConstants, sizeof(SInstancedMeshletPushConstants));

    const auto dispatchXSize = (pushConstants.maxMeshletCount * pushConstants.instanceCount) / 32 + 1;
    cmdList->dispatchMesh(dispatchXSize, 1, 1);
  }
}

bool gfx::CDebugDrawPass::createShaders()
{
  std::string_view shaderName = "DebugDraw";

  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};
  
  m_meshShader  = shaderFactory.createShader(shaderName.data(), "MS", nullptr, nvrhi::ShaderType::Mesh);
  m_pixelShader = shaderFactory.createShader(shaderName.data(), "PS", nullptr, nvrhi::ShaderType::Pixel);

  if (!checkShaderHandle(m_meshShader, FString{shaderName} + "MS"))
    return false;
  if (!checkShaderHandle(m_pixelShader, FString{shaderName} + "PS"))
    return false;

  return true;
}

bool gfx::CDebugDrawPass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
                    .setVisibility(nvrhi::ShaderType::Mesh | nvrhi::ShaderType::Pixel)
                    .addItem(nvrhi::BindingLayoutItem::VolatileConstantBuffer(0)) // b0: per frame render data
                    .addItem(nvrhi::BindingLayoutItem::PushConstants(1, sizeof(uint32))) //b1 LinesCount
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)); // t0: LineRender Item
  
  m_bindingLayout = m_device->createBindingLayout(layoutDesc);
  return m_bindingLayout != nullptr;
}

bool gfx::CDebugDrawPass::createPipeline(const nvrhi::FramebufferInfo& fbInfo)
{
  auto psoDesc = nvrhi::MeshletPipelineDesc{}
                 .setMeshShader(m_meshShader)
                 .setPixelShader(m_pixelShader)
                 .addBindingLayout(m_bindingLayout)
                 .setPrimType(nvrhi::PrimitiveType::TriangleList);

  psoDesc.renderState.rasterState.cullMode = nvrhi::RasterCullMode::None;

  m_pipeline = m_device->createMeshletPipeline(psoDesc, fbInfo);
  return m_pipeline != nullptr;
}

bool gfx::CDebugDrawPass::createFrameConstantBuffer()
{
  const auto frameBufferDesc = nvrhi::BufferDesc{}
                               .setIsConstantBuffer(true)
                               .setIsVolatile(true)
                               .setDebugName("MeshletFrameCB")
                               .setByteSize(sizeof(SGpuFrameConstants))
                               .setMaxVersions(3)
                               .enableAutomaticStateTracking(nvrhi::ResourceStates::ConstantBuffer);

  m_frameConstantBuffer = m_device->createBuffer(frameBufferDesc);
  return m_frameConstantBuffer != nullptr;
}