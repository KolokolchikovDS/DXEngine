module;
#include <nvrhi/nvrhi.h>
#include "Core/CheckMacros.h"
export module Engine.Graphics.RenderPassDescription;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPassInstance;

import Engine.Foundation.CoreTypes;

import <functional>;
import <optional>;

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
    uint32 size                      = 0;
    EResourceSlotType slotType       = EResourceSlotType::ShaderResource;
    EResourceType type               = EResourceType::Texture;
    ERenderResource resourceInstance = ERenderResource::Undefined;
  };
  
  class CRenderPassDesc
  {
  public:
    CRenderPassDesc(ERenderPassInstance pass, ERenderPassType type, FString csName)
      : m_mainShader(std::move(csName)),
        m_type(type),
        m_passInstance{pass}
    {
      if (type == ERenderPassType::Graphics || type == ERenderPassType::Meshlet)
        BROKEN_INVARIANT("A Pixel Shader must be set for the Graphics and Mesh passes.")
    }

    CRenderPassDesc(ERenderPassInstance pass, ERenderPassType type, FString mainShader, FString pixelShader)
      : m_mainShader(mainShader),
        m_pixelShader{pixelShader},
        m_type(type),
        m_passInstance{pass}
    {
      if (type == ERenderPassType::Compute)
        BROKEN_INVARIANT("Cannot set a Pixel Shader for a Compute Pass.")
    }

    CRenderPassDesc& addResource(ResourceDesc resourceDesc)
    {
      m_resources.push_back(std::move(resourceDesc));
      return *this;
    }

    const FVector<ResourceDesc>& resources() const noexcept { return m_resources; }

    FString mainShaderName() const noexcept { return m_mainShader; }
    std::optional<FString> pixelShaderName() const noexcept { return m_pixelShader; }
    ERenderPassType type() const noexcept { return m_type; }
    ERenderPassInstance passInstance() const noexcept { return m_passInstance; }

  private:
    FString m_mainShader{};
    std::optional<FString> m_pixelShader;
    ERenderPassType m_type             = ERenderPassType::Graphics;
    ERenderPassInstance m_passInstance = ERenderPassInstance::Undefined;
    FVector<ResourceDesc> m_resources;
  };


  constexpr ResourceDesc pushConstantsDesc(uint32 size) noexcept
  {
    return ResourceDesc{.size = size, .slotType = EResourceSlotType::ConstantBuffer, .type = EResourceType::PushConstants,
                        .resourceInstance = ERenderResource::Undefined};
  }

  constexpr ResourceDesc constantBufferDesc(ERenderResource resourceInstance) noexcept
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ConstantBuffer, .type = EResourceType::ConstantBuffer,
                        .resourceInstance = resourceInstance};
  }

  constexpr ResourceDesc structuredBufferSrvDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::StructuredBuffer,
                        .resourceInstance = resourceInstance};
  }

 constexpr  ResourceDesc structuredBufferUavDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::StructuredBuffer,
                        .resourceInstance = resourceInstance};
  }

  constexpr ResourceDesc rawBufferSrvDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::RawBuffer,
                        .resourceInstance = resourceInstance};
  }

  constexpr ResourceDesc rawBufferUavDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::RawBuffer,
                        .resourceInstance = resourceInstance};
  }

  constexpr ResourceDesc srvTextureDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::Texture,
                        .resourceInstance = resourceInstance};
  }

  constexpr ResourceDesc uavTextureDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::Texture,
                        .resourceInstance = resourceInstance};
  }
}