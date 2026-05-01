module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Types/SharedRenderTypes.h>
module Engine.Graphics.Backend.DebugDrawPass;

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

void gfx::CDebugDrawPass::resize()
{
  m_pipeline = nullptr;
}

void gfx::CDebugDrawPass::execute(
    nvrhi::CommandListHandle cmdList,
    const RenderResources& resources,
    const SRenderFrameContext& context,
    uint32 linesCount)
{
  if (!m_pipeline)
    createPipeline(resources.pFrameBuffer->getFramebufferInfo());

  SGpuFrameConstants gpuFrameConstants;
  gpuFrameConstants.view     = context.frameConstants.view;
  gpuFrameConstants.proj     = context.frameConstants.proj;
  gpuFrameConstants.viewProj = context.frameConstants.viewProj;
  gpuFrameConstants.frustum  = context.frameConstants.frustum;

  cmdList->writeBuffer(m_frameConstantBuffer, &gpuFrameConstants, sizeof(SGpuFrameConstants));

  auto bindingSetDesc = nvrhi::BindingSetDesc()
                        .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_frameConstantBuffer))
                        .addItem(nvrhi::BindingSetItem::PushConstants(1, sizeof(DebugLines)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, resources.debugLineRenderQueue));

  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::MeshletState state;
  state.pipeline    = m_pipeline;
  state.framebuffer = resources.pFrameBuffer;
  state.addBindingSet(bindingSet);
  state.viewport.addViewportAndScissorRect(resources.pFrameBuffer->getFramebufferInfo().getViewport());

  cmdList->setMeshletState(state);

  DebugLines lines;
  lines.linesCount = linesCount;
  cmdList->setPushConstants(&lines, sizeof(DebugLines));

  const auto dispatchXSize = linesCount / 64 + 1;
  cmdList->dispatchMesh(dispatchXSize, 1, 1);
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
                    .addItem(nvrhi::BindingLayoutItem::PushConstants(1, sizeof(DebugLines))) //b1 LinesCount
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
                               .setDebugName("DebugDrawCB")
                               .setByteSize(sizeof(SGpuFrameConstants))
                               .setMaxVersions(3)
                               .enableAutomaticStateTracking(nvrhi::ResourceStates::ConstantBuffer);

  m_frameConstantBuffer = m_device->createBuffer(frameBufferDesc);
  return m_frameConstantBuffer != nullptr;
}