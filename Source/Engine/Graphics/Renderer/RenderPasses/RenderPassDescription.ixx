export module Engine.Graphics.RenderPassDescription;

import Engine.Graphics.RenderResourceManager;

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
    uint32 size                      = 0;
    EResourceSlotType slotType       = EResourceSlotType::ShaderResource;
    EResourceType type               = EResourceType::Texture;
    ERenderResource resourceInstance = ERenderResource::Undefined;
  };

  class CRenderPassDescriptor
  {
  public:
    CRenderPassDescriptor& addResource(ResourceDesc resourceDesc)
    {
      m_resources.push_back(std::move(resourceDesc));
      return *this;
    }

    const FVector<ResourceDesc>& resources() const noexcept {return m_resources;}

  private:
    ShaderDesc m_mainShader{};
    std::optional<ShaderDesc> m_pixelShader;
    ERenderPassType m_type = ERenderPassType::Graphics;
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