module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
module Engine.Graphics.Backend.MeshletGPass;

import Engine.Graphics.Resources.ShaderFactory;
import Engine.Graphics.Utils;
import Engine.Graphics.Core.Types;
import Engine.Graphics.MeshletBuffer;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Render.Batch;


bool gfx::CMeshletGPass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo, const CGpuBuffersManager& buffManager)
{
  m_device         = device;
  m_buffersManager = &buffManager; // Сохраняем указатель на менеджер буферов

  if (!createShaders())
  {
    logError(__FUNCTION__, " - create shader failed");
    return false;
  }

  if (!createBindingLayout())
  {
    logError(__FUNCTION__, " - createBindingLayout failed");
    return false;
  }

  if (!createPipeline(fbInfo))
  {
    logError(__FUNCTION__, " - createGraphicPipeline failed");
    return false;
  }

  if (!createFrameConstantBuffer())
  {
    logError(__FUNCTION__, " - create frame constant buffer failed");
    return false;
  }

  return true;
}

void gfx::CMeshletGPass::resize()
{
  m_pipeline = nullptr;
}

void gfx::CMeshletGPass::execute(
    nvrhi::CommandListHandle cmdList,
    const SRenderResources& resources,
    const SRenderFrameContext& context,
    const CCullComputePass& cullPass)
{
  const auto fbInfo = resources.pFrameBuffer->getFramebufferInfo();
  if (!m_pipeline)
    createPipeline(fbInfo);

  SGpuFrameConstants gpuFrameConstants{};
  gpuFrameConstants.view       = context.frameConstants.view;
  gpuFrameConstants.proj       = context.frameConstants.proj;
  gpuFrameConstants.viewProj   = context.frameConstants.viewProj;
  gpuFrameConstants.frustum    = context.frameConstants.frustum;
  gpuFrameConstants.resolution = Vec2{(float)fbInfo.width, (float)fbInfo.height};

  cmdList->writeBuffer(m_frameConstantBuffer, &gpuFrameConstants, sizeof(SGpuFrameConstants));

  nvrhi::utils::ClearColorAttachment(cmdList, resources.pFrameBuffer, 0, nvrhi::Color(1.0f));
  nvrhi::utils::ClearDepthStencilAttachment(cmdList, resources.pFrameBuffer, 1, 0);

  const auto& meshletBuffer = m_buffersManager->meshletBuffer();

  // Binding set now includes t9: visible instances from cull pass
  auto bindingSetDesc = nvrhi::BindingSetDesc()
      .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_frameConstantBuffer))
      .addItem(nvrhi::BindingSetItem::PushConstants(1, sizeof(SInstancedMeshletPushConstants)))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.instanceDataBuffer))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, meshletBuffer.lodsBuffer()))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, meshletBuffer.vertexPositionsBuffer()))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, meshletBuffer.vertexAttributesBuffer()))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(4, meshletBuffer.meshletsBuffer()))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(5, meshletBuffer.meshletBoundsBuffer()))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(6, meshletBuffer.meshletVerticesBuffer()))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(7, meshletBuffer.meshletTrianglesBuffer()))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(8, meshletBuffer.meshletCones()))
      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(9, cullPass.visibleInstancesBuffer()))
      .addItem(nvrhi::BindingSetItem::RawBuffer_SRV(10, cullPass.indirectArgsBuffer()));

  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::MeshletState state;
  state.pipeline    = m_pipeline;
  state.framebuffer = resources.pFrameBuffer;
  state.indirectParams = cullPass.indirectArgsBuffer(); // indirect buffer for dispatchMeshIndirect
  state.addBindingSet(bindingSet);
  state.viewport.addViewportAndScissorRect(fbInfo.getViewport());

  cmdList->setMeshletState(state);

  SInstancedMeshletPushConstants pushConstants{};

  for (const auto& batch : context.batches)
  {
    const auto renderItem = meshletBuffer.meshletRenderItem(batch.meshId);
    if (renderItem.maxMeshletCount == 0)
      continue;

    pushConstants.lodsOffset      = renderItem.lodsOffset;
    pushConstants.lodsCount       = renderItem.lodsCount;
    pushConstants.instanceOffset  = batch.firstInstance;
    pushConstants.instanceCount   = batch.instanceCount;
    pushConstants.meshBounds      = Vec4{
        renderItem.bounds.center.x(), renderItem.bounds.center.y(),
        renderItem.bounds.center.z(), renderItem.bounds.radius};
    pushConstants.maxMeshletCount = renderItem.maxMeshletCount;

    cmdList->setPushConstants(&pushConstants, sizeof(SInstancedMeshletPushConstants));

    // Indirect dispatch: args are at byte offset 0 in the indirect buffer
    // maxDrawCount = 1 (one indirect command per batch)
    cmdList->dispatchMeshIndirect(0, 1);
  }
}

bool gfx::CMeshletGPass::createShaders()
{
  std::string_view shaderName = "MeshletGPass";

  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  m_amplShader  = shaderFactory.createShader(shaderName.data(), "AS", nullptr, nvrhi::ShaderType::Amplification);
  m_meshShader  = shaderFactory.createShader(shaderName.data(), "MS", nullptr, nvrhi::ShaderType::Mesh);
  m_pixelShader = shaderFactory.createShader(shaderName.data(), "PS", nullptr, nvrhi::ShaderType::Pixel);

  if (!checkShaderHandle(m_amplShader, FString{shaderName} + "AS"))
    return false;
  if (!checkShaderHandle(m_meshShader, FString{shaderName} + "MS"))
    return false;
  if (!checkShaderHandle(m_pixelShader, FString{shaderName} + "PS"))
    return false;

  return true;
}

bool gfx::CMeshletGPass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
  .setVisibility(nvrhi::ShaderType::Amplification | nvrhi::ShaderType::Mesh | nvrhi::ShaderType::Pixel)
  .addItem(nvrhi::BindingLayoutItem::VolatileConstantBuffer(0))
  .addItem(nvrhi::BindingLayoutItem::PushConstants(1, sizeof(SInstancedMeshletPushConstants)))
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0))  // t0: instance data
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1))  // t1: LODs
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(2))  // t2: vertex positions
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(3))  // t3: vertex attributes
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(4))  // t4: meshlets
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(5))  // t5: meshlet bounds
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(6))  // t6: meshlet vertices
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(7))  // t7: meshlet triangles
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(8))  // t8: meshlet cones
  .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(9))  // t9: visible instances
  .addItem(nvrhi::BindingLayoutItem::RawBuffer_SRV(10));        // t10: indirect args (for visibleCount)

  m_bindingLayout = m_device->createBindingLayout(layoutDesc);
  return m_bindingLayout != nullptr;
}


bool gfx::CMeshletGPass::createPipeline(const nvrhi::FramebufferInfo& fbInfo)
{
  auto psoDesc = nvrhi::MeshletPipelineDesc{}
                 .setAmplificationShader(m_amplShader)
                 .setMeshShader(m_meshShader)
                 .setPixelShader(m_pixelShader)
                 .addBindingLayout(m_bindingLayout)
                 .setPrimType(nvrhi::PrimitiveType::TriangleList);

  psoDesc.renderState.rasterState.cullMode = nvrhi::RasterCullMode::Back;

  m_pipeline = m_device->createMeshletPipeline(psoDesc, fbInfo);
  return m_pipeline != nullptr;
}

bool gfx::CMeshletGPass::createFrameConstantBuffer()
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