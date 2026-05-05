module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Types/SharedRenderTypes.h>
module Engine.Graphics.Backend.InstanceCullPass;

import Engine.Graphics.Resources.ShaderFactory;
import Engine.Graphics.Utils;
import Engine.Graphics.Core.Types;
import Engine.Graphics.MeshletBuffer;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Math;


bool gfx::CInstanceCullComputePass::init(nvrhi::IDevice* device, const CGpuBuffersManager& buffManager)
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

void gfx::CInstanceCullComputePass::execute(
    nvrhi::CommandListHandle cmdList,
    const RenderResources& resources,
    const RenderFrameCounts& frameCounts)
{
  cmdList->clearBufferUInt(m_frameCountsRawBuffer, 0);
  cmdList->clearBufferUInt(m_indirectArgsBuffer, 0);
  // Compute
  {
    auto bindingSetDesc = nvrhi::BindingSetDesc()
                          .addItem(nvrhi::BindingSetItem::PushConstants(0, sizeof(uint32)))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.frameDataBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, resources.monitorDataBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, resources.instancedBatchBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, resources.instanceDataBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(4, m_buffersManager->meshletBuffer().lodsBuffer()))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_UAV(0, m_visibleInstancesBuffer))
                          .addItem(nvrhi::BindingSetItem::RawBuffer_UAV(1, m_frameCountsRawBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_UAV(2, m_meshletCandidatesBuffer));
    nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayoutMainCS);

    nvrhi::ComputeState state;
    state.pipeline = m_pipelineMain;
    state.addBindingSet(bindingSet);
    cmdList->setComputeState(state);

    uint32 instanceCount = static_cast<uint32>(frameCounts.instanceCount);
    cmdList->setPushConstants(&instanceCount, sizeof(uint32));
    const uint32 dispatchX = (instanceCount + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
    cmdList->dispatch(dispatchX, 1, 1);
  }
  // Submit
  {
    auto bindingSetDesc = nvrhi::BindingSetDesc()
                          .addItem(nvrhi::BindingSetItem::RawBuffer_SRV(0, m_frameCountsRawBuffer))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_UAV(0, m_indirectArgsBuffer));
    nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayoutSubmit);

    nvrhi::ComputeState state;
    state.pipeline = m_pipelineSubmit;
    state.addBindingSet(bindingSet);
    cmdList->setComputeState(state);
    cmdList->dispatch(1, 1, 1);
  }
}

bool gfx::CInstanceCullComputePass::createShaders()
{
  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  {
    FString shaderName = "InstanceCull";
    m_computeShader    = shaderFactory.createShader(shaderName.data(), "CS", nullptr, nvrhi::ShaderType::Compute);
    if (!checkShaderHandle(m_computeShader, shaderName + "CS"))
      return false;
  }

  {
    FString shaderName    = "InstanceCullSubmit";
    m_computeSubmitShader = shaderFactory.createShader(shaderName.data(), "CS", nullptr, nvrhi::ShaderType::Compute);
    if (!checkShaderHandle(m_computeSubmitShader, shaderName + "CS"))
      return false;
  }

  return true;
}

bool gfx::CInstanceCullComputePass::createBindingLayout()
{
  {
    auto layoutDesc = nvrhi::BindingLayoutDesc{}
                      .setVisibility(nvrhi::ShaderType::Compute)
                      .addItem(nvrhi::BindingLayoutItem::PushConstants(0, sizeof(uint32))) // b0: instance count
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)) // t0: frame data
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1)) // t1: monitor data
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(2)) // t2: instanced batch payload
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(3)) // t3: instance data
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(4)) // t4: LODs

                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_UAV(0)) // u0: visible instances (output)
                      .addItem(nvrhi::BindingLayoutItem::RawBuffer_UAV(1)) // u1: frame counters Raw(output)
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_UAV(2)); // u2: MeshletRenderItem (output)

    m_bindingLayoutMainCS = m_device->createBindingLayout(layoutDesc);
    if (!m_bindingLayoutMainCS)
      return false;
  }

  {
    auto layoutDesc = nvrhi::BindingLayoutDesc{}
                      .setVisibility(nvrhi::ShaderType::Compute)
                      .addItem(nvrhi::BindingLayoutItem::RawBuffer_SRV(0)) // t0: frame counters
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_UAV(0)); // u0: indirect args


    m_bindingLayoutSubmit = m_device->createBindingLayout(layoutDesc);
    if (!m_bindingLayoutSubmit)
      return false;
  }
  return true;
}

bool gfx::CInstanceCullComputePass::createPipeline()
{
  {
    auto psoDesc = nvrhi::ComputePipelineDesc{}
                   .setComputeShader(m_computeShader)
                   .addBindingLayout(m_bindingLayoutMainCS);

    m_pipelineMain = m_device->createComputePipeline(psoDesc);
    if (!m_pipelineMain)
      return false;
  }
  {
    auto psoDesc = nvrhi::ComputePipelineDesc{}
                   .setComputeShader(m_computeSubmitShader)
                   .addBindingLayout(m_bindingLayoutSubmit);

    m_pipelineSubmit = m_device->createComputePipeline(psoDesc);
    if (!m_pipelineSubmit)
      return false;
  }
  return true;
}

bool gfx::CInstanceCullComputePass::createOutputBuffers()
{
  {
    const auto desc = nvrhi::BufferDesc{}
                      .setStructStride(sizeof(VisibleInstance))
                      .setByteSize(sizeof(VisibleInstance) * MAX_VISIBLE_INSTANCES)
                      .setCanHaveUAVs(true)
                      .enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess)
                      .setDebugName("Cull Visible Instances");

    m_visibleInstancesBuffer = m_device->createBuffer(desc);
    if (!m_visibleInstancesBuffer)
      return false;
  }

  {
    const auto desc = nvrhi::BufferDesc{}
                      .setStructStride(sizeof(MeshletRenderItem))
                      .setByteSize(sizeof(MeshletRenderItem) * MAX_VISIBLE_MESHLETS)
                      .setCanHaveUAVs(true)
                      .enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess)
                      .setDebugName("Per Meshlet Instance Indexes");

    m_meshletCandidatesBuffer = m_device->createBuffer(desc);
    if (!m_meshletCandidatesBuffer)
      return false;
  }

  {
    const auto desc = nvrhi::BufferDesc{}
                      .setIsDrawIndirectArgs(true)
                      .setStructStride(sizeof(DispatchIndirectArgs))
                      .setByteSize(sizeof(DispatchIndirectArgs) * 1)
                      .setCanHaveUAVs(true)
                      .enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess)
                      .setDebugName("Dispatch Indirect Args");

    m_indirectArgsBuffer = m_device->createBuffer(desc);
    if (!m_indirectArgsBuffer)
      return false;
  }

  {
    const auto desc = nvrhi::BufferDesc{}
                      .setCanHaveRawViews(true)
                      .setByteSize(FRAME_COUNTERS_BUFFER_SIZE)
                      .setCanHaveUAVs(true)
                      .enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess)
                      .setDebugName("Frame Counts Raw Buffer");

    m_frameCountsRawBuffer = m_device->createBuffer(desc);
    if (!m_frameCountsRawBuffer)
      return false;
  }

  return true;
}