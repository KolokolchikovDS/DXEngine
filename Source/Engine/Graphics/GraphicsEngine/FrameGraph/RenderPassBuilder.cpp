module;
#include <nvrhi/nvrhi.h>
#include "Core/CheckMacros.h"
module Engine.Graphics.RenderPassBuilder;

import Engine.Graphics.RenderPassUtils;


gfx::CRenderPassBuilder::CRenderPassBuilder(
    nvrhi::DeviceHandle device,
    const CRenderResourceManager& resourceManager,
    const dx12::CD3D12FrameManager& frameManager,
    CShaderFactory& shaderFactory)
  : m_device(device),
    m_resourceManager(resourceManager),
    m_frameManager{frameManager},
    m_shaderFactory{shaderFactory}
{
}

gfx::CRenderPass gfx::CRenderPassBuilder::buildRenderPass(
    CRenderPassDesc passDesc,
    PassExecuteFunction executeFunction,
    nvrhi::RenderState renderState) const
{
  // Resourceless passes (e.g. DLSS evaluate, which uses native objects only) get
  // no bindings: the validation layer rejects empty layouts (visibility None).
  nvrhi::BindingLayoutHandle bindingLayout;
  nvrhi::BindingSetHandle bindingSet;
  if (!passDesc.resources().empty())
  {
    bindingLayout = createBindingLayout(m_device, m_resourceManager, passDesc);
    bindingSet    = createBindingSet(m_device, m_resourceManager, bindingLayout, passDesc);
  }

  const auto sceneFallbackInfo = passDesc.rendersToScene() ? m_frameManager.sceneFramebufferInfo() : m_frameManager.framebufferInfo();
  const auto& fbInfo           = passDesc.hasFramebufferInfoOverride() ? passDesc.framebufferInfoOverride() : sceneFallbackInfo;

  auto pipeline = PipelineVariant{};
  const auto bindlessLayout = passDesc.useBindlessTextures() ? m_resourceManager.bindlessTextureLayout() : nvrhi::BindingLayoutHandle{};
  switch (passDesc.type())
  {
    case ERenderPassType::None:
      break;
    case ERenderPassType::Compute:
      pipeline = createComputePipeline(m_device, bindingLayout, passDesc, m_shaderFactory, bindlessLayout);
      break;
    case ERenderPassType::Meshlet:
      pipeline = createMeshletPipeline(m_device, bindingLayout, passDesc, fbInfo, std::move(renderState), m_shaderFactory, bindlessLayout);
      break;
    case ERenderPassType::Graphics:
      pipeline = createGraphicPipeline(m_device, bindingLayout, passDesc, fbInfo, std::move(renderState), m_shaderFactory, bindlessLayout);
      break;
    default: NOT_IMPLEMENTED()
  }

  nvrhi::MeshletPipelineHandle wireframePipeline;
  if (passDesc.wireframeVariant() && passDesc.type() == ERenderPassType::Meshlet)
  {
    nvrhi::RenderState wireframeState;
    wireframeState.rasterState.fillMode = nvrhi::RasterFillMode::Wireframe;
    wireframeState.rasterState.cullMode = nvrhi::RasterCullMode::None;
    wireframePipeline = createMeshletPipeline(m_device, bindingLayout, passDesc, fbInfo, wireframeState, m_shaderFactory, bindlessLayout);
  }

  nvrhi::MeshletPipelineHandle extraMeshletPipeline;
  if (!passDesc.extraMeshletPipelineShaderName().empty() && passDesc.type() == ERenderPassType::Meshlet)
  {
    CRenderPassDesc extraDesc{passDesc.passInstance(), ERenderPassType::Meshlet, passDesc.extraMeshletPipelineShaderName()};

    nvrhi::RenderState extraState;
    if (passDesc.hasExtraMeshletRenderState())
    {
      extraState = passDesc.extraMeshletRenderState();
    }
    else
    {
      extraState.rasterState.cullMode                = nvrhi::RasterCullMode::None;
      extraState.depthStencilState.depthTestEnable   = false;
      extraState.depthStencilState.depthWriteEnable  = false;
      setAlphaBlendState(extraState);
    }
    extraMeshletPipeline = createMeshletPipeline(m_device, bindingLayout, extraDesc, fbInfo, extraState, m_shaderFactory, bindlessLayout);
  }

  nvrhi::MeshletPipelineHandle doubleSidedMeshletPipeline;
  nvrhi::MeshletPipelineHandle doubleSidedExtraMeshletPipeline;
  if (passDesc.doubleSidedVariant() && passDesc.type() == ERenderPassType::Meshlet)
  {
    nvrhi::RenderState doubleSidedState;
    doubleSidedState.rasterState.cullMode = nvrhi::RasterCullMode::None;
    doubleSidedMeshletPipeline = createMeshletPipeline(m_device, bindingLayout, passDesc, fbInfo, doubleSidedState, m_shaderFactory, bindlessLayout);

    if (!passDesc.extraMeshletPipelineShaderName().empty())
    {
      CRenderPassDesc extraDesc{passDesc.passInstance(), ERenderPassType::Meshlet, passDesc.extraMeshletPipelineShaderName()};
      nvrhi::RenderState extraState = passDesc.hasExtraMeshletRenderState() ? passDesc.extraMeshletRenderState() : nvrhi::RenderState{};
      extraState.rasterState.cullMode = nvrhi::RasterCullMode::None;
      doubleSidedExtraMeshletPipeline = createMeshletPipeline(m_device, bindingLayout, extraDesc, fbInfo, extraState, m_shaderFactory, bindlessLayout);
    }
  }

  // The surface-writing pair of the meshlet draw: same bindings and geometry stage, but the pipelines
  // are built against the G-buffer framebuffer, whose attachments the pixel shader writes instead of
  // the lit color.
  nvrhi::MeshletPipelineHandle gBufferMeshletPipeline;
  nvrhi::MeshletPipelineHandle gBufferDoubleSidedMeshletPipeline;
  if (passDesc.gBufferVariant() && passDesc.type() == ERenderPassType::Meshlet)
  {
    CRenderPassDesc gBufferDesc{passDesc.passInstance(), ERenderPassType::Meshlet, "MeshletGBuffer"};
    const auto& gBufferFbInfo = m_frameManager.sceneGBufferFramebufferInfo();

    nvrhi::RenderState gBufferState;
    gBufferState.rasterState.cullMode = nvrhi::RasterCullMode::Back;
    gBufferMeshletPipeline = createMeshletPipeline(m_device, bindingLayout, gBufferDesc, gBufferFbInfo, gBufferState, m_shaderFactory, bindlessLayout);

    nvrhi::RenderState gBufferDoubleSidedState;
    gBufferDoubleSidedState.rasterState.cullMode = nvrhi::RasterCullMode::None;
    gBufferDoubleSidedMeshletPipeline =
        createMeshletPipeline(m_device, bindingLayout, gBufferDesc, gBufferFbInfo, gBufferDoubleSidedState, m_shaderFactory, bindlessLayout);
  }

  return CRenderPass{m_resourceManager, std::move(passDesc), bindingLayout, bindingSet, pipeline, std::move(executeFunction), wireframePipeline, extraMeshletPipeline, doubleSidedMeshletPipeline, doubleSidedExtraMeshletPipeline, gBufferMeshletPipeline, gBufferDoubleSidedMeshletPipeline};
}