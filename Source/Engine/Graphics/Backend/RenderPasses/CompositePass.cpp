module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.CompositePass;

import Engine.Foundation.FileSystem;
import Engine.Graphics.Utils;
import Engine.Graphics.Resources.ShaderFactory;
import Engine.Foundation.Logger;


bool gfx::CCompositePass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfoEx& fbInfo)
{
  m_device      = device;
  m_commandList = m_device->createCommandList();

  
  if (!createShaders())
  {
    logError("CCompositePass::init - create shader failed");
    return false;
  }

  if (!createBindingLayout())
  {
    logError("CCompositePass::init - create binding layout failed");
    return false;
  }

  if (!createSampler())
  {
    logError("CCompositePass::init - create sampler failed");
    return false;
  }

  if (!createGraphicPipeline(fbInfo))
  {
    logError("CCompositePass::init - create PSO failed");
    return false;
  }
  
  return true;
}

void gfx::CCompositePass::resize()
{
  m_graphicsPipeline = nullptr;
}

void gfx::CCompositePass::execute(nvrhi::IFramebuffer* pFramebuffer, nvrhi::TextureHandle textTexture)
{
  if (!m_graphicsPipeline)
    createGraphicPipeline(pFramebuffer->getFramebufferInfo());

   m_commandList->open();
  
  auto bindingSetDesc = nvrhi::BindingSetDesc() 
                        .addItem(nvrhi::BindingSetItem::Texture_SRV(0, textTexture, textTexture->getDesc().format))
                        .addItem(nvrhi::BindingSetItem::Sampler(0, m_sampler));
  nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout); 

  
  nvrhi::GraphicsState state;
  state.pipeline    = m_graphicsPipeline;
  state.framebuffer = pFramebuffer;
  state.addBindingSet(bindingSet);
  state.viewport.addViewportAndScissorRect(pFramebuffer->getFramebufferInfo().getViewport());
  m_commandList->setGraphicsState(state);
  
  nvrhi::DrawArguments args;
  args.vertexCount = 3;
  m_commandList->draw(args);

  m_commandList->close();
  m_device->executeCommandList(m_commandList);
}

bool gfx::CCompositePass::createShaders()
{
  const std::string_view shaderName = "composite";

  const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
  CShaderFactory shaderFactory{m_device, shaderPath};

  m_vertexShader = shaderFactory.createShader(shaderName.data(), "VS", nullptr, nvrhi::ShaderType::Vertex);
  m_pixelShader  = shaderFactory.createShader(shaderName.data(), "PS", nullptr, nvrhi::ShaderType::Pixel);

  if (!checkShaderHandle(m_vertexShader, shaderName))
    return false;
  if (!checkShaderHandle(m_pixelShader, shaderName))
    return false;
  return true;
}

bool gfx::CCompositePass::createBindingLayout()
{
  auto layoutDesc = nvrhi::BindingLayoutDesc{}
  .setVisibility(nvrhi::ShaderType::Pixel)
  .addItem(nvrhi::BindingLayoutItem::Texture_SRV(0))
  .addItem(nvrhi::BindingLayoutItem::Sampler(0));

  m_bindingLayout = m_device->createBindingLayout(layoutDesc);
  return m_bindingLayout != nullptr;
}

bool gfx::CCompositePass::createGraphicPipeline(const nvrhi::FramebufferInfoEx& fbInfo)
{
  auto psoDesc = nvrhi::GraphicsPipelineDesc{}
  .setVertexShader(m_vertexShader)
  .setPixelShader(m_pixelShader)
  .addBindingLayout(m_bindingLayout)
  .setPrimType(nvrhi::PrimitiveType::TriangleList);
  psoDesc.renderState.blendState.targets[0].blendEnable = true;
  psoDesc.renderState.blendState.targets[0].srcBlend = nvrhi::BlendFactor::SrcAlpha;
  psoDesc.renderState.blendState.targets[0].destBlend = nvrhi::BlendFactor::InvSrcAlpha;
  psoDesc.renderState.blendState.targets[0].srcBlendAlpha = nvrhi::BlendFactor::One;
  psoDesc.renderState.blendState.targets[0].destBlendAlpha = nvrhi::BlendFactor::One;

  m_graphicsPipeline = m_device->createGraphicsPipeline(psoDesc, fbInfo);
  return m_graphicsPipeline != nullptr;
}

bool gfx::CCompositePass::createSampler()
{
  nvrhi::SamplerDesc samplerDesc;
  samplerDesc.addressU = samplerDesc.addressV = nvrhi::SamplerAddressMode::Clamp;
  m_sampler = m_device->createSampler(samplerDesc);
  return m_sampler != nullptr;
}