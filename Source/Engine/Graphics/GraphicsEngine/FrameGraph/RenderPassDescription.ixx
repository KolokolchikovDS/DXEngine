module;
#include "Core/CheckMacros.h"
#include <functional>
#include <nvrhi/nvrhi.h>
#include <optional>
export module Engine.Graphics.RenderPassDescription;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPassInstance;

import Engine.Foundation.CoreTypes;


export namespace gfx
{
  enum class ERenderPassType
  {
    Graphics,
    Compute,
    Meshlet,
  };

  enum class EShaderType
  {
    Vertex,
    Pixel,
    Mesh,
    Compute,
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
    uint32 size                = 0;
    EResourceSlotType slotType = EResourceSlotType::ShaderResource;
    EResourceType type         = EResourceType::Texture;
    EBufferInstance buffer     = EBufferInstance::Undefined;
    ETextureInstance texture   = ETextureInstance::Undefined;
    ESamplerInstance sampler   = ESamplerInstance::Undefined;
  };

  class CRenderPassDesc
  {
  public:
    CRenderPassDesc(ERenderPassInstance pass, ERenderPassType type, FString shaderName)
      : m_shaderName(std::move(shaderName)),
        m_type(type),
        m_passInstance{pass}
    {
    }
    
    CRenderPassDesc& addResource(ResourceDesc resourceDesc)
    {
      m_resources.push_back(std::move(resourceDesc));
      return *this;
    }

    CRenderPassDesc& setUseBindlessTextures(bool value) noexcept
    {
      m_useBindlessTextures = value;
      return *this;
    }

    CRenderPassDesc& setWireframeVariant(bool value) noexcept
    {
      m_wireframeVariant = value;
      return *this;
    }

    CRenderPassDesc& setExtraMeshletPipeline(FString shaderName)
    {
      m_extraMeshletPipelineShaderName = std::move(shaderName);
      return *this;
    }

    const FVector<ResourceDesc>& resources() const noexcept { return m_resources; }

    const FString& shaderName() const noexcept { return m_shaderName; }
    ERenderPassType type() const noexcept { return m_type; }
    ERenderPassInstance passInstance() const noexcept { return m_passInstance; }
    bool useBindlessTextures() const noexcept { return m_useBindlessTextures; }
    bool wireframeVariant() const noexcept { return m_wireframeVariant; }
    const FString& extraMeshletPipelineShaderName() const noexcept { return m_extraMeshletPipelineShaderName; }

  private:
    FString m_shaderName{};
    ERenderPassType m_type             = ERenderPassType::Graphics;
    ERenderPassInstance m_passInstance = ERenderPassInstance::Undefined;
    FVector<ResourceDesc> m_resources;
    bool m_useBindlessTextures = false;
    bool m_wireframeVariant    = false;
    FString m_extraMeshletPipelineShaderName{};
  };


  constexpr ResourceDesc pushConstantsDesc(uint32 size) noexcept
  {
    return ResourceDesc{
        .size = size,
        .slotType = EResourceSlotType::ConstantBuffer,
        .type = EResourceType::PushConstants,
        .buffer = EBufferInstance::Undefined};
  }

  constexpr ResourceDesc constantBufferDesc(EBufferInstance buffer) noexcept
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ConstantBuffer, .type = EResourceType::ConstantBuffer, .buffer = buffer};
  }

  constexpr ResourceDesc structuredBufferSrvDesc(EBufferInstance buffer)
  {
    return ResourceDesc{
        .size = 0,
        .slotType = EResourceSlotType::ShaderResource,
        .type = EResourceType::StructuredBuffer,
        .buffer = buffer};
  }

  constexpr ResourceDesc structuredBufferUavDesc(EBufferInstance buffer)
  {
    return ResourceDesc{
        .size = 0,
        .slotType = EResourceSlotType::UnorderedAccess,
        .type = EResourceType::StructuredBuffer,
        .buffer = buffer};
  }

  constexpr ResourceDesc rawBufferSrvDesc(EBufferInstance buffer)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::RawBuffer, .buffer = buffer};
  }

  constexpr ResourceDesc rawBufferUavDesc(EBufferInstance buffer)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::RawBuffer, .buffer = buffer};
  }

  constexpr ResourceDesc textureSrvDesc(ETextureInstance texture)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::Texture, .texture = texture};
  }

  constexpr ResourceDesc textureUavDesc(ETextureInstance texture)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::Texture, .texture = texture};
  }

  constexpr ResourceDesc samplerDesc(ESamplerInstance sampler)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::Sampler, .type = EResourceType::Sampler, .sampler = sampler};
  }
}