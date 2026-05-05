module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Types/SharedRenderTypes.h>
module Engine.Graphics.Backend.MeshletCullPass;

import Engine.Graphics.Resources.ShaderFactory;
import Engine.Graphics.Utils;
import Engine.Graphics.Core.Types;
import Engine.Graphics.MeshletBuffer;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Math;


bool gfx::CMeshletCullComputePass::init(nvrhi::IDevice* device, const CGpuBuffersManager& buffManager)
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

void gfx::CMeshletCullComputePass::execute(
    nvrhi::CommandListHandle cmdList,
    const RenderResources& resources,
    nvrhi::BufferHandle visibleInstances,
    nvrhi::BufferHandle meshletCandidates,
    nvrhi::BufferHandle instanceCullIndirectArgs,
    nvrhi::BufferHandle frameCounters)
{
  // Compute
  {
    const auto& meshletBuffer = m_buffersManager->meshletBuffer();
    auto bindingSetDesc       = nvrhi::BindingSetDesc()
                                .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.frameDataBuffer))
                                .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, resources.monitorDataBuffer))
                                .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, resources.instanceDataBuffer))
                                .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, meshletBuffer.meshletBoundsBuffer()))
                                .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(4, meshletBuffer.meshletCones()))
                                .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(5, visibleInstances))
                                .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(6, meshletCandidates))

                                .addItem(nvrhi::BindingSetItem::RawBuffer_UAV(0, frameCounters))
                                .addItem(nvrhi::BindingSetItem::StructuredBuffer_UAV(1, m_visibleMeshletsBuffer));
    
    nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayoutMainCS);

    nvrhi::ComputeState state;
    state.pipeline = m_pipelineMain;
    state.addBindingSet(bindingSet);
    state.indirectParams = instanceCullIndirectArgs;
    cmdList->setComputeState(state);

    cmdList->clearBufferUInt(m_indirectArgsBuffer, 0);
    cmdList->dispatchIndirect(0);
  }
  // Submit
  {
    auto bindingSetDesc = nvrhi::BindingSetDesc()
                          .addItem(nvrhi::BindingSetItem::RawBuffer_SRV(0, frameCounters))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_UAV(0, m_indirectArgsBuffer));
    nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayoutSubmit);

    nvrhi::ComputeState state;
    state.pipeline = m_pipelineSubmit;
    state.addBindingSet(bindingSet);
    cmdList->setComputeState(state);
    cmdList->dispatch(1, 1, 1);
  }
}

bool gfx::CMeshletCullComputePass::createShaders()
{
  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  {
    FString shaderName = "MeshletCull";
    m_computeShader    = shaderFactory.createShader(shaderName.data(), "CS", nullptr, nvrhi::ShaderType::Compute);
    if (!checkShaderHandle(m_computeShader, shaderName + "CS"))
      return false;
  }

  {
    FString shaderName    = "MeshletCullSubmit";
    m_computeSubmitShader = shaderFactory.createShader(shaderName.data(), "CS", nullptr, nvrhi::ShaderType::Compute);
    if (!checkShaderHandle(m_computeSubmitShader, shaderName + "CS"))
      return false;
  }

  return true;
}

bool gfx::CMeshletCullComputePass::createBindingLayout()
{
  {
    auto layoutDesc = nvrhi::BindingLayoutDesc{}
                      .setVisibility(nvrhi::ShaderType::Compute)
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)) // t0: frame data
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1)) // t1: monitor data
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(2)) // t2: instance data
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(3)) // t3: Meshlet Bounds
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(4)) // t4: Meshlet Cones
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(5)) // t5: Visible Instances
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(6)) // t6: Meshlet Candidates

                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_UAV(0)) // u0: Frame Counters (output)
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_UAV(1)); // u1: Visible Meshlets (output)

    m_bindingLayoutMainCS = m_device->createBindingLayout(layoutDesc);
    if (!m_bindingLayoutMainCS)
      return false;
  }

  {
    auto layoutDesc = nvrhi::BindingLayoutDesc{}
                      .setVisibility(nvrhi::ShaderType::Compute)
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)) // t0: frame counters
                      .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_UAV(0)); // u0: indirect args

    m_bindingLayoutSubmit = m_device->createBindingLayout(layoutDesc);
    if (!m_bindingLayoutSubmit)
      return false;
  }
  return true;
}

bool gfx::CMeshletCullComputePass::createPipeline()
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

bool gfx::CMeshletCullComputePass::createOutputBuffers()
{
  {
    const auto desc = nvrhi::BufferDesc{}
                      .setStructStride(sizeof(MeshletRenderItem))
                      .setByteSize(sizeof(MeshletRenderItem) * MAX_VISIBLE_MESHLETS)
                      .setCanHaveUAVs(true)
                      .enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess)
                      .setDebugName("Visible Meshlets");

    m_visibleMeshletsBuffer = m_device->createBuffer(desc);
    if (!m_visibleMeshletsBuffer)
      return false;
  }

  {
    const auto desc = nvrhi::BufferDesc{}
                      .setStructStride(sizeof(DispatchIndirectArgs))
                      .setByteSize(sizeof(DispatchIndirectArgs) * 1)
                      .setCanHaveUAVs(true)
                      .enableAutomaticStateTracking(nvrhi::ResourceStates::UnorderedAccess)
                      .setDebugName("MS Dispatch Indirect Args");

    m_indirectArgsBuffer = m_device->createBuffer(desc);
    if (!m_indirectArgsBuffer)
      return false;
  }

  return true;
}