module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Shared/SharedRenderTypes.h>
module Engine.Graphics.DebugDrawPass;

import Engine.Graphics.ShaderFactory;
import Engine.Graphics.Utils;
import Engine.Graphics.Core.Types;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;


bool gfx::CDebugDrawPass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo, const CRenderResourceManager& buffManager)
{
  m_device         = device;
  m_resources = &buffManager; // Сохраняем указатель на менеджер буферов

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

  return true;
}

void gfx::CDebugDrawPass::resize()
{
  m_pipeline = nullptr;
}

void gfx::CDebugDrawPass::execute(
    nvrhi::CommandListHandle cmdList,
    const RenderResources& resources,
    const RenderFrameCounts& counts)
{
  if (!m_pipeline)
    createPipeline(resources.pFrameBuffer->getFramebufferInfo());

  auto bindingSetDesc = nvrhi::BindingSetDesc()
                        .addItem(nvrhi::BindingSetItem::PushConstants(0, sizeof(DebugLinesCount)))
                        .addItem(nvrhi::BindingSetItem::ConstantBuffer(1, m_resources->bufferHandle(EBufferInstance::FrameData)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, m_resources->bufferHandle(EBufferInstance::DebugLinesRenderQueue)));

  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::MeshletState state;
  state.pipeline    = m_pipeline;
  state.framebuffer = resources.pFrameBuffer;
  state.addBindingSet(bindingSet);
  state.viewport.addViewportAndScissorRect(resources.pFrameBuffer->getFramebufferInfo().getViewport());

  cmdList->setMeshletState(state);

  DebugLinesCount lines;
  lines.linesCount = static_cast<uint32>(counts.debugLinesCount);
  cmdList->setPushConstants(&lines, sizeof(DebugLinesCount));

  const auto dispatchXSize = static_cast<uint32>(counts.debugLinesCount) / 64 + 1;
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
                    .addItem(nvrhi::BindingLayoutItem::PushConstants(0, sizeof(DebugLinesCount))) //b0 LinesCount
                    .addItem(nvrhi::BindingLayoutItem::ConstantBuffer(1)) // b1: frame data
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1)); // t1: LineRender Item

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