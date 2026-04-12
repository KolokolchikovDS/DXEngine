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
    logError("CDebugDrawPass::init - create shader failed");
    return false;
  }

  if (!createBindingLayout())
  {
    logError("CDebugDrawPass::init - createBindingLayout failed");
    return false;
  }

  if (!createPipeline())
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

  auto bindingSetDesc = nvrhi::BindingSetDesc()
                        .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_frameConstantBuffer))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.debugLineRenderQueue));

  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::ComputeState state;
  state.pipeline    = m_pipeline;
  state.addBindingSet(bindingSet);
  cmdList->setComputeState(state);
  
  const auto dispatchXSize =  64 + 1; // TODO: need compute dispatchXSize
  cmdList->dispatch(dispatchXSize, 1, 1);
}

bool gfx::CCullComputePass::createShaders()
{
  std::string_view shaderName = "Cull";

  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  m_computeShader  = shaderFactory.createShader(shaderName.data(), "CS", nullptr, nvrhi::ShaderType::Compute);
  
  if (!checkShaderHandle(m_computeShader, FString{shaderName} + "CS"))
    return false;
  
  return true;
}

bool gfx::CCullComputePass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
                    .setVisibility(nvrhi::ShaderType::Mesh | nvrhi::ShaderType::Pixel)
                    .addItem(nvrhi::BindingLayoutItem::VolatileConstantBuffer(0)) // b0: per frame render data
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0));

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