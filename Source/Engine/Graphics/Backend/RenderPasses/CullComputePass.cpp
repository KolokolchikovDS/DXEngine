module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Types/SharedRenderTypes.h>
module Engine.Graphics.Backend.CullPass;

import Engine.Graphics.Resources.ShaderFactory;
import Engine.Graphics.Utils;
import Engine.Graphics.Core.Types;
import Engine.Graphics.MeshletBuffer;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Math;


bool gfx::CCullComputePass::init(nvrhi::IDevice* device, const CGpuBuffersManager& buffManager)
{
  m_device         = device;
  m_buffersManager = &buffManager;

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

  if (!createPipeline())
  {
    logError(__FUNCTION__, " - createComputePipeline failed");
    return false;
  }

  if (!createFrameConstantBuffer())
  {
    logError(__FUNCTION__, " - create frame constant buffer failed");
    return false;
  }

  if (!createOutputBuffers())
  {
    logError(__FUNCTION__, " - create output buffers failed");
    return false;
  }

  return true;
}

void gfx::CCullComputePass::execute(
    nvrhi::CommandListHandle cmdList,
    const SRenderResources& resources,
    const SRenderFrameContext& context)
{
  const auto fbInfo = resources.pFrameBuffer->getFramebufferInfo();

  // TODO: NEED CREATE ONCE
  SGpuFrameConstants gpuFrameConstants{};
  gpuFrameConstants.view       = context.frameConstants.view;
  gpuFrameConstants.proj       = context.frameConstants.proj;
  gpuFrameConstants.viewProj   = context.frameConstants.viewProj;
  gpuFrameConstants.frustum    = context.frameConstants.frustum;
  gpuFrameConstants.resolution = Vec2{(float)fbInfo.width, (float)fbInfo.height};

  cmdList->writeBuffer(m_frameConstantBuffer, &gpuFrameConstants, sizeof(SGpuFrameConstants));

  const auto& meshletBuffer = m_buffersManager->meshletBuffer();

  for (const auto& batch : context.batches)
  {
    const auto& renderItem = meshletBuffer.meshletRenderItem(batch.meshId);
    if (renderItem.lod0MeshletsCount == 0)
      continue;

    // Clear indirect args buffer to zero before each batch
    uint32 zeros[4] = {0, 0, 0, 0};
    cmdList->writeBuffer(m_indirectArgsBuffer, zeros, sizeof(zeros));

    // Build binding set per batch (because push constants differ)
    auto bindingSetDesc = nvrhi::BindingSetDesc()
                          .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_frameConstantBuffer))
                          .addItem(nvrhi::BindingSetItem::PushConstants(1, sizeof(SInstancedMeshletPushConstants)))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.instanceDataBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, meshletBuffer.lodsBuffer()))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_UAV(0, m_visibleInstancesBuffer))
                          .addItem(nvrhi::BindingSetItem::RawBuffer_UAV(1, m_indirectArgsBuffer));

    nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

    nvrhi::ComputeState state;
    state.pipeline = m_pipeline;
    state.addBindingSet(bindingSet);
    cmdList->setComputeState(state);

    SInstancedMeshletPushConstants pushConstants{};
    pushConstants.lodsOffset     = renderItem.lodBufferOffset;
    pushConstants.lodsCount      = renderItem.lodsCount;
    pushConstants.instanceOffset = batch.firstInstance;
    pushConstants.instanceCount  = batch.instanceCount;
    pushConstants.meshBounds     = Vec4{
        renderItem.meshBounds.center.x(), renderItem.meshBounds.center.y(),
        renderItem.meshBounds.center.z(), renderItem.meshBounds.radius};
    pushConstants.maxMeshletCount = renderItem.lod0MeshletsCount;

    cmdList->setPushConstants(&pushConstants, sizeof(SInstancedMeshletPushConstants));

    const uint32 dispatchX = (batch.instanceCount + c_computeGroupSizeX - 1) / c_computeGroupSizeX;
    cmdList->dispatch(dispatchX, 1, 1);
  }
}

bool gfx::CCullComputePass::createShaders()
{
  std::string_view shaderName = "Cull";
  const auto shaderPath       = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  m_computeShader = shaderFactory.createShader(shaderName.data(), "CS", nullptr, nvrhi::ShaderType::Compute);
  if (!checkShaderHandle(m_computeShader, FString{shaderName} + "CS"))
    return false;

  return true;
}

bool gfx::CCullComputePass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
                    .setVisibility(nvrhi::ShaderType::Compute)
                    .addItem(nvrhi::BindingLayoutItem::VolatileConstantBuffer(0)) // b0: frame data
                    .addItem(nvrhi::BindingLayoutItem::PushConstants(1, sizeof(SInstancedMeshletPushConstants))) // b1: push constants
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)) // t0: instance data
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1)) // t1: LODs
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_UAV(0)) // u0: visible instances (output)
                    .addItem(nvrhi::BindingLayoutItem::RawBuffer_UAV(1)); // u1: indirect args (output)

  m_bindingLayout = m_device->createBindingLayout(layoutDesc);
  return m_bindingLayout != nullptr;
}

bool gfx::CCullComputePass::createPipeline()
{
  auto psoDesc = nvrhi::ComputePipelineDesc{}
                 .setComputeShader(m_computeShader)
                 .addBindingLayout(m_bindingLayout);

  m_pipeline = m_device->createComputePipeline(psoDesc);
  return m_pipeline != nullptr;
}

bool gfx::CCullComputePass::createFrameConstantBuffer()
{
  const auto desc = nvrhi::BufferDesc{}
                    .setIsConstantBuffer(true)
                    .setIsVolatile(true)
                    .setDebugName("CullFrameCB")
                    .setByteSize(sizeof(SGpuFrameConstants))
                    .setMaxVersions(3)
                    .enableAutomaticStateTracking(nvrhi::ResourceStates::ConstantBuffer);

  m_frameConstantBuffer = m_device->createBuffer(desc);
  return m_frameConstantBuffer != nullptr;
}

bool gfx::CCullComputePass::createOutputBuffers()
{
  // Visible instances buffer — structured buffer with UAV
  {
    const auto desc = nvrhi::BufferDesc{}
                      .setStructStride(sizeof(VisibleInstance))
                      .setByteSize(sizeof(VisibleInstance) * c_maxVisibleInstances)
                      .setCanHaveUAVs(true)
                      .enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess)
                      .setDebugName("CullVisibleInstances");

    m_visibleInstancesBuffer = m_device->createBuffer(desc);
    if (!m_visibleInstancesBuffer)
      return false;
  }

  // Indirect args buffer — raw (byte address) buffer with UAV
  // Layout: 3x uint (DispatchMesh args) + 1x uint (visible count)
  {
    const auto desc = nvrhi::BufferDesc{}
                      .setByteSize(16) // 4 uints * 4 bytes
                      .setCanHaveUAVs(true)
                      .setCanHaveRawViews(true)
                      .setIsDrawIndirectArgs(true)
                      .enableAutomaticStateTracking(
                          nvrhi::ResourceStates::IndirectArgument |  nvrhi::ResourceStates::ShaderResource)
                      .setDebugName("CullIndirectArgs");

    m_indirectArgsBuffer = m_device->createBuffer(desc);
    if (!m_indirectArgsBuffer)
      return false;
  }

  return true;
}