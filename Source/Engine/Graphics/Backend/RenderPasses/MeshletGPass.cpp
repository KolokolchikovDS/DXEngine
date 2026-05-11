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
import Engine.Foundation.Math;


bool gfx::CMeshletGPass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo, const CGpuBuffersManager& buffManager)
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

  if (!createPipeline(fbInfo))
  {
    logError(__FUNCTION__, " - createGraphicPipeline failed");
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
    const RenderResources& resources,
    const CMeshletCullComputePass& meshletCullPass,
    const CInstanceCullComputePass& instanceCullPass)
{
  const auto fbInfo = resources.pFrameBuffer->getFramebufferInfo();
  if (!m_pipeline)
    createPipeline(fbInfo);

  nvrhi::utils::ClearColorAttachment(cmdList, resources.pFrameBuffer, 0, nvrhi::Color(1.0f));
  nvrhi::utils::ClearDepthStencilAttachment(cmdList, resources.pFrameBuffer, 1, 0);

  const auto& meshletBuffer = m_buffersManager->meshletBuffer();

  auto bindingSetDesc = nvrhi::BindingSetDesc()
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, meshletCullPass.visibleMeshletsBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, instanceCullPass.visibleInstancesBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, resources.instanceDataBuffer))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, meshletBuffer.vertexBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(4, meshletBuffer.meshletsBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(5, meshletBuffer.meshletVerticesBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(6, meshletBuffer.meshletTrianglesBuffer()))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(7, resources.monitorDataBuffer))
                        .addItem(nvrhi::BindingSetItem::RawBuffer_SRV(8, instanceCullPass.frameCountsBuffer()));


  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::MeshletState state;
  state.pipeline       = m_pipeline;
  state.framebuffer    = resources.pFrameBuffer;
  state.indirectParams = meshletCullPass.indirectArgsBuffer();
  state.addBindingSet(bindingSet);
  state.viewport.addViewportAndScissorRect(fbInfo.getViewport());

  cmdList->setMeshletState(state);

  cmdList->dispatchMeshIndirect(0, 1);
}

bool gfx::CMeshletGPass::createShaders()
{
  std::string_view shaderName = "MeshletGPass";

  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  // Компилируем только MS и PS
  m_meshShader  = shaderFactory.createShader(shaderName.data(), "MS", nullptr, nvrhi::ShaderType::Mesh);
  m_pixelShader = shaderFactory.createShader(shaderName.data(), "PS", nullptr, nvrhi::ShaderType::Pixel);

  if (!checkShaderHandle(m_meshShader, FString{shaderName} + "MS"))
    return false;
  if (!checkShaderHandle(m_pixelShader, FString{shaderName} + "PS"))
    return false;

  return true;
}

bool gfx::CMeshletGPass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
                    .setVisibility(nvrhi::ShaderType::Mesh | nvrhi::ShaderType::Pixel)
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0)) // t0: g_meshletRenderItems
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1)) // t1: g_visibleInstances
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(2)) // t2: g_instanceData
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(3)) // t3: g_vertexes
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(4)) // t4: g_meshlets
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(5)) // t5: g_meshletVertices
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(6)) // t6:  g_meshletTriangles
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(7)) // t7: g_monitorData
                    .addItem(nvrhi::BindingLayoutItem::RawBuffer_SRV(8)); // t8: g_frameCounters


  m_bindingLayout = m_device->createBindingLayout(layoutDesc);
  return m_bindingLayout != nullptr;
}

bool gfx::CMeshletGPass::createPipeline(const nvrhi::FramebufferInfo& fbInfo)
{
  auto psoDesc = nvrhi::MeshletPipelineDesc{}
                 .setMeshShader(m_meshShader)
                 .setPixelShader(m_pixelShader)
                 .addBindingLayout(m_bindingLayout)
                 .setPrimType(nvrhi::PrimitiveType::TriangleList);

  psoDesc.renderState.rasterState.cullMode = nvrhi::RasterCullMode::Back;

  m_pipeline = m_device->createMeshletPipeline(psoDesc, fbInfo);
  return m_pipeline != nullptr;
}