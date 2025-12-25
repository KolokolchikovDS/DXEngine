module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.ScreenSpaceTextPass;

import <string>;

bool gfx::CScreenSpaceTextPass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfoEx& fbInfo)
{
  m_device      = device;
  m_commandList = m_device->createCommandList();

  if (!createShaders())
  {
    logError("CScreenSpaceTextPass::init - create shader failed");
    return false;
  }

  if (!createGraphicPipeline(fbInfo))
  {
    logError("CScreenSpaceTextPass::init - createGraphicPipeline failed");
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

  if (!createResolveTexture(fbInfo.width, fbInfo.height))
  {
    logError("CScreenSpaceTextPass::init - createResolveTexture failed");
    return false;
  }


  return true;
}

void gfx::CScreenSpaceTextPass::resize()
{
  m_pipeline          = nullptr;
  m_renderTextTexture = nullptr;
  m_textFramebuffer   = nullptr;
  m_resolveTexture    = nullptr;
}

void gfx::CScreenSpaceTextPass::execute(const nvrhi::FramebufferInfoEx& sceneFbInfo)
{
  if (!m_textFramebuffer)
  {
    createTextPassTexture(sceneFbInfo.width, sceneFbInfo.height);
    initFrameBuffer();
    createResolveTexture(sceneFbInfo.width, sceneFbInfo.height);
    createGraphicPipeline(m_textFramebuffer->getFramebufferInfo());
  }

  m_commandList->open();
  m_commandList->clearTextureFloat(m_renderTextTexture, nvrhi::TextureSubresourceSet{}, nvrhi::Color(0.0f));

  nvrhi::MeshletState state;
  state.pipeline    = m_pipeline;
  state.framebuffer = m_textFramebuffer;
  nvrhi::ViewportState viewportState;
  viewportState.addViewportAndScissorRect(
      nvrhi::Viewport(float(m_textFramebuffer->getFramebufferInfo().width), float(m_textFramebuffer->getFramebufferInfo().height)));
  state.viewport = viewportState;

  m_commandList->setMeshletState(state);

  m_commandList->dispatchMesh(1);

  m_commandList->resolveTexture(m_resolveTexture, nvrhi::TextureSubresourceSet{}, m_renderTextTexture, nvrhi::TextureSubresourceSet{});

  m_commandList->close();
  m_device->executeCommandList(m_commandList);
}

nvrhi::TextureHandle gfx::CScreenSpaceTextPass::resolveTexture() const noexcept
{
  return m_resolveTexture;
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

bool gfx::CScreenSpaceTextPass::createInputLayout()
{
  return true;
}

bool gfx::CScreenSpaceTextPass::createBindingLayout()
{
  return true;
}

bool gfx::CScreenSpaceTextPass::createGraphicPipeline(const nvrhi::FramebufferInfoEx& fbInfo)
{
  nvrhi::MeshletPipelineDesc psoDesc;
  psoDesc.MS                                            = m_meshShader;
  psoDesc.PS                                            = m_pixelShader;
  psoDesc.primType                                      = nvrhi::PrimitiveType::TriangleList;
  psoDesc.renderState.depthStencilState.depthTestEnable = false;
  psoDesc.renderState.rasterState.cullMode              = nvrhi::RasterCullMode::None;

  m_pipeline = m_device->createMeshletPipeline(psoDesc, fbInfo);
  return m_pipeline != nullptr;
}

bool gfx::CScreenSpaceTextPass::createTextPassTexture(uint32 width, uint32 height)
{
  nvrhi::TextureDesc textureDesc;
  textureDesc.dimension = nvrhi::TextureDimension::Texture2DMS;
  textureDesc.width          = width;
  textureDesc.height         = height;
  textureDesc.sampleCount    = 4;
  textureDesc.sampleQuality  = 0;
  textureDesc.mipLevels      = 1;
  textureDesc.format         = nvrhi::Format::SRGBA8_UNORM;
  textureDesc.debugName      = "Render Text Texture";
  textureDesc.isRenderTarget = true;
  textureDesc.isUAV          = false;
  textureDesc.clearValue     = nvrhi::Color(0.f);
  textureDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::RenderTarget);

  m_renderTextTexture = m_device->createTexture(textureDesc);

  return m_renderTextTexture != nullptr;
}

bool gfx::CScreenSpaceTextPass::initFrameBuffer()
{
  nvrhi::FramebufferDesc fbDesc;
  fbDesc.addColorAttachment(m_renderTextTexture);
  m_textFramebuffer = m_device->createFramebuffer(fbDesc);
  return m_textFramebuffer != nullptr;
}

bool gfx::CScreenSpaceTextPass::createResolveTexture(uint32 width, uint32 height)
{
  nvrhi::TextureDesc textureDesc;
  textureDesc.width            = width;
  textureDesc.height           = height;
  textureDesc.sampleCount      = 1;
  textureDesc.sampleQuality    = 0;
  textureDesc.mipLevels        = 1;
  textureDesc.format           = nvrhi::Format::SRGBA8_UNORM;
  textureDesc.debugName        = "Render Text Resolve Texture";
  textureDesc.isRenderTarget   = true;
  textureDesc.isShaderResource = true;
  textureDesc.isUAV            = false;
  textureDesc.clearValue       = nvrhi::Color(0.f);
  textureDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::ResolveDest);

  m_resolveTexture = m_device->createTexture(textureDesc);

  return m_resolveTexture != nullptr;
}