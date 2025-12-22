module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.ScreenSpaceTextPass;

import Engine.Foundation.FileSystem;
import Engine.Graphics.ShaderFactory;
import Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

namespace gfx
{
  export class CScreenSpaceTextPass
  {
  public:
    bool init(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo)
    {
      m_device = device;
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
      
      return true;
    }


    void resize()
    {
      m_pipeline = nullptr;
    }

    void execute(nvrhi::IFramebuffer*  pFrameBuffer)
    {
      if (!m_pipeline)
        createGraphicPipeline(pFrameBuffer->getFramebufferInfo());

      m_commandList->open();
      
      nvrhi::MeshletState state;
      state.pipeline = m_pipeline;
      state.framebuffer = pFrameBuffer;
      state.viewport.addViewportAndScissorRect(pFrameBuffer->getFramebufferInfo().getViewport());

      m_commandList->setMeshletState(state);
        
      m_commandList->dispatchMesh(1);

      m_commandList->close();
      m_device->executeCommandList(m_commandList);
        
    }

  private:
    bool createShaders()
    {
      std::string_view shaderName = "renderText";

      const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
      CShaderFactory shaderFactory{m_device, shaderPath};

      m_amplificationShader = shaderFactory.createShader(shaderName.data(), "AS", nullptr, nvrhi::ShaderType::Amplification);
      m_meshShader          = shaderFactory.createShader(shaderName.data(), "MS", nullptr, nvrhi::ShaderType::Mesh);
      m_pixelShader         = shaderFactory.createShader(shaderName.data(), "PS", nullptr, nvrhi::ShaderType::Pixel);

      if (!checkShaderHandle(m_amplificationShader, FString{shaderName} + "AS"))
        return false;
      if (!checkShaderHandle(m_meshShader, FString{shaderName} + "MS"))
        return false;
      if (!checkShaderHandle(m_pixelShader, FString{shaderName} + "PS"))
        return false;
      return true;
    }

    bool createInputLayout()
    {
      return true;
    }

    bool createBindingLayout()
    {
      return true;
    }

    bool createGraphicPipeline(const nvrhi::FramebufferInfo& fbInfo)
    {
      nvrhi::MeshletPipelineDesc psoDesc;
      psoDesc.AS = m_amplificationShader;
      psoDesc.MS = m_meshShader;
      psoDesc.PS = m_pixelShader;
      psoDesc.primType = nvrhi::PrimitiveType::TriangleList;
      psoDesc.renderState.depthStencilState.depthTestEnable = false;

      m_pipeline = m_device->createMeshletPipeline(psoDesc, fbInfo);
      return m_pipeline != nullptr;
    }

    nvrhi::DeviceHandle m_device;
    nvrhi::CommandListHandle m_commandList;
    
    nvrhi::ShaderHandle m_amplificationShader;
    nvrhi::ShaderHandle m_meshShader;
    nvrhi::ShaderHandle m_pixelShader;

    nvrhi::MeshletPipelineHandle m_pipeline;
  };
}