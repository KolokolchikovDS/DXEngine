module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
module Engine.Graphics.Backend.CullPass;

import Engine.Graphics.Resources.ShaderFactory;
import Engine.Graphics.Utils;
import Engine.Graphics.Core.Types;
import Engine.Graphics.MeshletBuffer;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;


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

void gfx::CCullComputePass::execute(
    nvrhi::CommandListHandle cmdList,
    const SRenderResources& resources,
    const SRenderFrameContext& context)
{
  SGpuFrameConstants gpuFrameConstants;
  gpuFrameConstants.view     = context.frameConstants.view;
  gpuFrameConstants.proj     = context.frameConstants.proj;
  gpuFrameConstants.viewProj = context.frameConstants.viewProj;
  gpuFrameConstants.frustum  = context.frameConstants.frustum;

  cmdList->writeBuffer(m_frameConstantBuffer, &gpuFrameConstants, sizeof(SGpuFrameConstants));

  const auto& meshletBuffer = m_buffersManager->meshletBuffer();
  auto bindingSetDesc       = nvrhi::BindingSetDesc()
                        .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_frameConstantBuffer))
                        .addItem(nvrhi::BindingSetItem::PushConstants(1, sizeof(SInstancedMeshletPushConstants)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.instanceDataBuffer))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, meshletBuffer.lodsBuffer()));

  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::ComputeState state;
  state.pipeline = m_pipeline;
  state.addBindingSet(bindingSet);
  cmdList->setComputeState(state);

  const auto dispatchXSize = 64 + 1; // TODO: need compute dispatchXSize
  cmdList->dispatch(dispatchXSize, 1, 1);
}

bool gfx::CCullComputePass::createShaders()
{
  std::string_view shaderName = "Cull";

  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  m_computeShader = shaderFactory.createShader(shaderName.data(), "CS", nullptr, nvrhi::ShaderType::Compute);

  if (!checkShaderHandle(m_computeShader, FString{shaderName} + "CS"))
    return false;

  return true;
}

bool gfx::CCullComputePass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
                    .setVisibility(nvrhi::ShaderType::Amplification | nvrhi::ShaderType::Mesh | nvrhi::ShaderType::Pixel)
                    .addItem(nvrhi::BindingLayoutItem::VolatileConstantBuffer(0)) // b0: per frame render data
                    .addItem(nvrhi::BindingLayoutItem::PushConstants(1, sizeof(SInstancedMeshletPushConstants))) //b1
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)) // t0: Instance Data
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1)); // t1:  LODs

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
  const auto frameBufferDesc = nvrhi::BufferDesc{}
                               .setIsConstantBuffer(true)
                               .setIsVolatile(true)
                               .setDebugName("CullCB")
                               .setByteSize(sizeof(SGpuFrameConstants))
                               .setMaxVersions(2)
                               .enableAutomaticStateTracking(nvrhi::ResourceStates::ConstantBuffer);

  m_frameConstantBuffer = m_device->createBuffer(frameBufferDesc);
  return m_frameConstantBuffer != nullptr;
}