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

  if (!createOutputBuffers())
  {
    logError(__FUNCTION__, " - create output buffers failed");
    return false;
  }

  return true;
}

void gfx::CCullComputePass::execute(
    nvrhi::CommandListHandle cmdList,
    const RenderResources& resources,
    const RenderFrameContext& context)
{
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
                          .addItem(nvrhi::BindingSetItem::PushConstants(0, sizeof(InstancedMeshletPushConstants)))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.frameDataBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, resources.monitorDataBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, resources.instanceDataBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, meshletBuffer.lodsBuffer()))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_UAV(0, m_visibleInstancesBuffer))
                          .addItem(nvrhi::BindingSetItem::RawBuffer_UAV(1, m_indirectArgsBuffer));

    nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

    nvrhi::ComputeState state;
    state.pipeline = m_pipeline;
    state.addBindingSet(bindingSet);
    cmdList->setComputeState(state);

    InstancedMeshletPushConstants pushConstants{};
    pushConstants.lodsOffset      = renderItem.lodBufferOffset;
    pushConstants.lodsCount       = renderItem.lodsCount;
    pushConstants.instanceOffset  = batch.firstInstance;
    pushConstants.instanceCount   = batch.instanceCount;
    pushConstants.meshBounds      = renderItem.meshBounds;
    pushConstants.maxMeshletCount = renderItem.lod0MeshletsCount;

    cmdList->setPushConstants(&pushConstants, sizeof(InstancedMeshletPushConstants));

    const uint32 dispatchX = (batch.instanceCount + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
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
                    .addItem(nvrhi::BindingLayoutItem::PushConstants(0, sizeof(InstancedMeshletPushConstants))) // b0: push constants
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)) // t0: frame data
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1)) // t0: monitor data
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(2)) // t1: instance data
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(3)) // t2: LODs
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
                          nvrhi::ResourceStates::IndirectArgument | nvrhi::ResourceStates::ShaderResource)
                      .setDebugName("CullIndirectArgs");

    m_indirectArgsBuffer = m_device->createBuffer(desc);
    if (!m_indirectArgsBuffer)
      return false;
  }

  return true;
}