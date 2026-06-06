module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPassBuilder;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;

import <optional>;


export namespace gfx
{
  enum class EPipeLineType
  {
    Graphics,
    Compute,
    Mesh,
  };

  enum class EShaderType
  {
    Vertex,
    Pixel,
    Mesh,
    Compute,
  };

  struct ShaderDesc
  {
    FStringView name;
    FStringView entryPoint;
    EShaderType type;
  };

  enum class EResourceSlotType
  {
    ShaderResource, // t slot
    UnorderedAccess, // u slot
    ConstantBuffer, // b slot
    Sampler, // s slot
  };

  enum class EResourceType
  {
    Texture,
    StructuredBuffer,
    RawBuffer,
    ConstantBuffer,
    PushConstants,
    Sampler,
  };
  
  struct ResourceDesc
  {
    EResourceSlotType slotType;
    EResourceType type;
    ERenderResource resource;
  };

  struct RenderPassDesc
  {
    EPipeLineType pipeLineType;

    ShaderDesc mainShader;
    std::optional<ShaderDesc> pixelShader;

    FVector<ResourceDesc> resources;
  };


  class RenderPassBuilder
  {
  public:
    RenderPassBuilder(nvrhi::DeviceHandle device, const CRenderResourceManager& resourceManager)
      : m_device(device),
        m_resourceManager(resourceManager)
    {
    }

    

  private:
    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager& m_resourceManager;
  };
}