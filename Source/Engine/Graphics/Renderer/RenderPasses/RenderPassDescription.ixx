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
    Mesh,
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
    CRenderPassDesc(ERenderPassInstance pass, ERenderPassType type, FStringView csName)
      : m_mainShader(csName),
        m_type(type),
        m_passInstance{pass}
    {
      if (type == ERenderPassType::Graphics || type == ERenderPassType::Mesh)
        BROKEN_INVARIANT("A Pixel Shader must be set for the Graphics and Mesh passes.")
    }

    CRenderPassDesc(ERenderPassInstance pass, ERenderPassType type, FStringView mainShader, FStringView pixelShader)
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

    FStringView mainShaderName() const noexcept { return m_mainShader; }
    std::optional<FStringView> pixelShaderName() const noexcept { return m_pixelShader; }
    ERenderPassType type() const noexcept { return m_type; }
    ERenderPassInstance passInstance() const noexcept { return m_passInstance; }

  private:
    FStringView m_mainShader{};
    std::optional<FStringView> m_pixelShader;
    ERenderPassType m_type             = ERenderPassType::Graphics;
    ERenderPassInstance m_passInstance = ERenderPassInstance::Undefined;
    FVector<ResourceDesc> m_resources;
  };


  ResourceDesc pushConstantsDesc(uint32 size) noexcept
  {
    return ResourceDesc{.size = size, .slotType = EResourceSlotType::ConstantBuffer, .type = EResourceType::PushConstants,
                        .resourceInstance = ERenderResource::Undefined};
  }

  ResourceDesc constantsBufferDesc(ERenderResource resourceInstance) noexcept
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ConstantBuffer, .type = EResourceType::ConstantBuffer,
                        .resourceInstance = resourceInstance};
  }

  ResourceDesc srvStructuredBufferDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::StructuredBuffer,
                        .resourceInstance = resourceInstance};
  }

  ResourceDesc uavStructuredBufferDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::StructuredBuffer,
                        .resourceInstance = resourceInstance};
  }

  ResourceDesc srvRawBufferDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::RawBuffer,
                        .resourceInstance = resourceInstance};
  }

  ResourceDesc uavRawBufferDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::RawBuffer,
                        .resourceInstance = resourceInstance};
  }

  ResourceDesc srvTextureDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::Texture,
                        .resourceInstance = resourceInstance};
  }

  ResourceDesc uavTextureDesc(ERenderResource resourceInstance)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::Texture,
                        .resourceInstance = resourceInstance};
  }
}