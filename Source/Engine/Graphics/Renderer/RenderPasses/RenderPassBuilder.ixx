export module Engine.Graphics.RenderPassBuilder;

import Engine.Foundation.CoreTypes;

import <optional>;


namespace gfx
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
    FString name;
    FString entryPoint;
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
    
  };
  
}