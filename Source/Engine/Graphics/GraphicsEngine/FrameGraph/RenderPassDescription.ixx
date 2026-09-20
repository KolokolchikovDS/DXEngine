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
    None, // feature-injection pass without a pipeline (e.g. DLSS evaluate)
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
    AccelStruct,
  };

  // Mip slice selector for texture views: whole resource by default, a single
  // mip for UAVs that address pyramid levels individually (e.g. GTAO depth).
  constexpr uint32 c_allMips = 0xFFFFFFFFu;

  struct ResourceDesc
  {
    uint32 size                = 0;
    EResourceSlotType slotType = EResourceSlotType::ShaderResource;
    EResourceType type         = EResourceType::Texture;
    EBufferInstance buffer     = EBufferInstance::Undefined;
    ETextureInstance texture   = ETextureInstance::Undefined;
    ESamplerInstance sampler   = ESamplerInstance::Undefined;
    EAccelStructInstance accelStruct = EAccelStructInstance::Undefined;
    uint32 mipSlice            = c_allMips;
    uint32 arraySlices         = 1;

    // Binds the previous frame's copy of a frame sliced target: the frame managers keep one slice per
    // frame in flight, and the temporal resampling reads the slice the frame before this one filled.
    bool prevFrame             = false;
  };

  class CRenderPassDesc
  {
  public:
    CRenderPassDesc(ERenderPassInstance pass, ERenderPassType type, FString shaderName);

    CRenderPassDesc& addResource(ResourceDesc resourceDesc);

    CRenderPassDesc& setUseBindlessTextures(bool value) noexcept;

    CRenderPassDesc& setWireframeVariant(bool value) noexcept;
    // Adds the two surface-writing variants of the meshlet draw ("MeshletGBuffer") and builds their
    // pipelines against the G-buffer framebuffer; the pass picks between the pairs per frame.
    CRenderPassDesc& setGBufferVariant(bool value) noexcept;

    CRenderPassDesc& setDoubleSidedVariant(bool value) noexcept;

    CRenderPassDesc& setRendersToScene(bool value) noexcept;

    // Pipeline compatibility override: when set, the meshlet/graphics pipeline is
    // created against this info instead of the scene/present framebuffer (e.g. the
    // depth-only sun shadow framebuffer). Execution still uses the framebuffer
    // passed to the execute function, which must match this info.
    CRenderPassDesc& setFramebufferInfoOverride(const nvrhi::FramebufferInfo& info);

    CRenderPassDesc& setPrimitiveType(nvrhi::PrimitiveType value) noexcept;

    CRenderPassDesc& setExtraMeshletPipeline(FString shaderName);

    CRenderPassDesc& setExtraMeshletPipeline(FString shaderName, nvrhi::RenderState renderState);

    const FVector<ResourceDesc>& resources() const noexcept { return m_resources; }

    const FString& shaderName() const noexcept { return m_shaderName; }
    ERenderPassType type() const noexcept { return m_type; }
    ERenderPassInstance passInstance() const noexcept { return m_passInstance; }
    bool useBindlessTextures() const noexcept { return m_useBindlessTextures; }
    bool wireframeVariant() const noexcept { return m_wireframeVariant; }
    bool gBufferVariant() const noexcept { return m_gBufferVariant; }
    bool doubleSidedVariant() const noexcept { return m_doubleSidedVariant; }
    bool rendersToScene() const noexcept { return m_rendersToScene; }
    nvrhi::PrimitiveType primitiveType() const noexcept { return m_primitiveType; }
    const FString& extraMeshletPipelineShaderName() const noexcept { return m_extraMeshletPipelineShaderName; }
    const nvrhi::RenderState& extraMeshletRenderState() const noexcept { return m_extraMeshletRenderState; }
    bool hasExtraMeshletRenderState() const noexcept { return m_extraMeshletRenderStateValid; }
    bool hasFramebufferInfoOverride() const noexcept { return m_framebufferInfoOverrideValid; }
    const nvrhi::FramebufferInfo& framebufferInfoOverride() const noexcept { return m_framebufferInfoOverride; }

  private:
    FString m_shaderName{};
    ERenderPassType m_type             = ERenderPassType::Graphics;
    ERenderPassInstance m_passInstance = ERenderPassInstance::Undefined;
    FVector<ResourceDesc> m_resources;
    bool m_useBindlessTextures = false;
    bool m_wireframeVariant    = false;
    bool m_gBufferVariant      = false;
    bool m_doubleSidedVariant  = false;
    bool m_rendersToScene = false;
    nvrhi::PrimitiveType m_primitiveType = nvrhi::PrimitiveType::TriangleList;
    FString m_extraMeshletPipelineShaderName{};
    nvrhi::RenderState m_extraMeshletRenderState{};
    bool m_extraMeshletRenderStateValid = false;
    nvrhi::FramebufferInfo m_framebufferInfoOverride{};
    bool m_framebufferInfoOverrideValid = false;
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

  // The previous frame's copy of a frame sliced texture, for the passes that resample against what the
  // frame before this one produced.
  constexpr ResourceDesc texturePrevSrvDesc(ETextureInstance texture)
  {
    ResourceDesc desc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::Texture, .texture = texture};
    desc.prevFrame = true;
    return desc;
  }

  // Single mip view: the pyramid passes read one level and write another, so no mip is bound as a
  // shader resource and an unordered access view at the same time.
  constexpr ResourceDesc textureSrvMipDesc(ETextureInstance texture, uint32 mipSlice)
  {
    ResourceDesc desc{.size = 0, .slotType = EResourceSlotType::ShaderResource, .type = EResourceType::Texture, .texture = texture};
    desc.mipSlice = mipSlice;
    return desc;
  }

  constexpr ResourceDesc textureUavDesc(ETextureInstance texture)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::Texture, .texture = texture};
  }

  constexpr ResourceDesc textureUavMipDesc(ETextureInstance texture, uint32 mipSlice, uint32 arraySlices = 1)
  {
    ResourceDesc desc{.size = 0, .slotType = EResourceSlotType::UnorderedAccess, .type = EResourceType::Texture, .texture = texture};
    desc.mipSlice    = mipSlice;
    desc.arraySlices = arraySlices;
    return desc;
  }

  constexpr ResourceDesc samplerDesc(ESamplerInstance sampler)
  {
    return ResourceDesc{.size = 0, .slotType = EResourceSlotType::Sampler, .type = EResourceType::Sampler, .sampler = sampler};
  }

  // Ray tracing acceleration structure (inline ray queries read it in the shader like any other
  // shader resource). Bound at the next free t slot.
  constexpr ResourceDesc accelStructSrvDesc(EAccelStructInstance accelStruct)
  {
    return ResourceDesc{.size = 0,
                        .slotType = EResourceSlotType::ShaderResource,
                        .type = EResourceType::AccelStruct,
                        .accelStruct = accelStruct};
  }
}