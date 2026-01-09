module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.ScreenSpaceTextPass;

import Engine.Graphics.Resources.Utils;

import Engine.Foundation.Math;

import <string>;

bool gfx::CScreenSpaceTextPass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfoEx& fbInfo, const CGpuBuffersManager& buffManager)
{
  m_device         = device;
  m_commandList    = m_device->createCommandList();
  m_buffersManager = &buffManager;

  if (!createShaders())
  {
    logError("CScreenSpaceTextPass::init - create shader failed");
    return false;
  }
  
  if (!createTextPassTexture(fbInfo.width, fbInfo.height))
  {
    logError("CScreenSpaceTextPass::init - createTextPassTexture failed");
    return false;
  }
  if (!initFrameBuffer())
  {
    logError("CScreenSpaceTextPass::init - initFrameBuffer failed");
    return false;
  }

  if (!createBindingLayout())
  {
    logError("CScreenSpaceTextPass::init - createBindingLayout failed");
    return false;
  }

  if (!createPipeline(fbInfo))
  {
    logError("CScreenSpaceTextPass::init - createGraphicPipeline failed");
    return false;
  }
  
  return true;
}

void gfx::CScreenSpaceTextPass::resize()
{
  m_pipeline          = nullptr;
  m_renderTextTexture = nullptr;
  m_textFramebuffer   = nullptr;
  m_msaaTexture       = nullptr;
}

void gfx::CScreenSpaceTextPass::execute(const nvrhi::FramebufferInfoEx& sceneFbInfo, const SScreenSpaceTextContext& textContext)
{
  if (textContext.glyphCount == 0)
    return;
  
  if (!m_textFramebuffer)
  {
    createTextPassTexture(sceneFbInfo.width, sceneFbInfo.height);
    initFrameBuffer();
    createPipeline(m_textFramebuffer->getFramebufferInfo());
  }

  m_commandList->open();
  m_commandList->clearTextureFloat(m_msaaTexture, nvrhi::TextureSubresourceSet{}, nvrhi::Color(0.0f));

  const auto width  = static_cast<float>(m_textFramebuffer->getFramebufferInfo().width);
  const auto height = static_cast<float>(m_textFramebuffer->getFramebufferInfo().height);

  const auto projMatrix = math::createOrthoOffCenterLH(width, height).transpose();

  const auto& textBuffers = m_buffersManager->textBuffers();
  auto bindingSetDesc = nvrhi::BindingSetDesc()
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(0, textBuffers.glyphVertexBuffer.gpuBuffer(0)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(1, textBuffers.glyphTrianglesBuffer.gpuBuffer(0)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, textBuffers.glyphPerPrimitiveBuffer.gpuBuffer(0)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, textBuffers.glypletInfoBuffer.gpuBuffer(0)))
                        .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(4, textBuffers.textRenderQueueBuffer.gpuBuffer(0)))
                        .addItem(nvrhi::BindingSetItem::PushConstants(0, sizeof(Matrix)));

  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

  nvrhi::MeshletState state;
  state.pipeline    = m_pipeline;
  state.framebuffer = m_textFramebuffer;
  state.addBindingSet(bindingSet);

  nvrhi::ViewportState viewportState;

  viewportState.addViewportAndScissorRect(nvrhi::Viewport(width, height));
  state.viewport = viewportState;

  m_commandList->setMeshletState(state);

  m_commandList->setPushConstants(&projMatrix, sizeof(Matrix));

  // TODO: We need to run the Amplification Shader instead of the Mesh Shader to count the vertices and primitives in a glyph.
  // TODO: The number of dispatch calls should be calculated based on the text-rendering queue for this frame.
  m_commandList->dispatchMesh(textContext.glyphCount);

  m_commandList->resolveTexture(m_renderTextTexture, nvrhi::TextureSubresourceSet{}, m_msaaTexture, nvrhi::TextureSubresourceSet{});
  m_commandList->close();
  m_device->executeCommandList(m_commandList);
}

nvrhi::TextureHandle gfx::CScreenSpaceTextPass::resultTexture() const noexcept
{
  return m_renderTextTexture;
}

bool gfx::CScreenSpaceTextPass::createShaders()
{
  std::string_view shaderName = "renderText";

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


bool gfx::CScreenSpaceTextPass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
                    .setVisibility(nvrhi::ShaderType::Mesh | nvrhi::ShaderType::Pixel)
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(0))
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(1))
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(2))
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(3))
                    .addItem(nvrhi::BindingLayoutItem::StructuredBuffer_SRV(4))
                    .addItem(nvrhi::BindingLayoutItem::PushConstants(0, sizeof(Matrix)));

  m_bindingLayout = m_device->createBindingLayout(layoutDesc);
  return m_bindingLayout != nullptr;
}

bool gfx::CScreenSpaceTextPass::createPipeline(const nvrhi::FramebufferInfoEx& fbInfo)
{
  nvrhi::MeshletPipelineDesc psoDesc;
  psoDesc.MS                                            = m_meshShader;
  psoDesc.PS                                            = m_pixelShader;
  psoDesc.primType                                      = nvrhi::PrimitiveType::TriangleList;
  psoDesc.renderState.depthStencilState.depthTestEnable = false;
  psoDesc.renderState.rasterState.cullMode              = nvrhi::RasterCullMode::None;
  psoDesc.addBindingLayout(m_bindingLayout);
  m_pipeline = m_device->createMeshletPipeline(psoDesc, fbInfo);
  return m_pipeline != nullptr;
}

bool gfx::CScreenSpaceTextPass::createTextPassTexture(uint32 width, uint32 height)
{
  nvrhi::TextureDesc msaaDesc;
  msaaDesc.dimension      = nvrhi::TextureDimension::Texture2DMS;
  msaaDesc.width          = width;
  msaaDesc.height         = height;
  msaaDesc.sampleCount    = 4; 
  msaaDesc.sampleQuality  = 0;
  msaaDesc.mipLevels      = 1;
  msaaDesc.format         = nvrhi::Format::SRGBA8_UNORM;
  msaaDesc.debugName      = "Text MSAA Target";
  msaaDesc.isRenderTarget = true;
  msaaDesc.isUAV          = false;
  msaaDesc.clearValue     = nvrhi::Color(0.f);
  msaaDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::RenderTarget); 

  m_msaaTexture = m_device->createTexture(msaaDesc);

  if (!m_msaaTexture) return false;
  
  nvrhi::TextureDesc resolveDesc = msaaDesc;
  resolveDesc.dimension = nvrhi::TextureDimension::Texture2D;
  resolveDesc.sampleCount    = 1; 
  resolveDesc.debugName      = "Render Text Texture (Resolved)";
  resolveDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::ShaderResource);
  m_renderTextTexture = m_device->createTexture(resolveDesc);

  return m_renderTextTexture != nullptr;
}

bool gfx::CScreenSpaceTextPass::initFrameBuffer()
{
  nvrhi::FramebufferDesc fbDesc;
  fbDesc.addColorAttachment(m_msaaTexture); 
  m_textFramebuffer = m_device->createFramebuffer(fbDesc);
  return m_textFramebuffer != nullptr;
}