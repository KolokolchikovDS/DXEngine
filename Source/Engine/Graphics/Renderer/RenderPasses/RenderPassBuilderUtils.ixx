module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.RenderPassBuilder:Utils;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.ShaderFactory;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.FileSystem;

import <optional>;

namespace gfx
{
  struct BindingSlots;

  FString getShaderEntryPoint(nvrhi::ShaderType type)
  {
    switch (type)
    {
      case nvrhi::ShaderType::Compute:
        return FString{"CS"};
      case nvrhi::ShaderType::Amplification:
        return FString{"AS"};
      case nvrhi::ShaderType::Mesh:
        return FString{"MS"};
      case nvrhi::ShaderType::Vertex:
        return FString{"VS"};
      case nvrhi::ShaderType::Pixel:
        return FString{"PS"};
      default: BROKEN_INVARIANT("Not implemented")
    }
  }

  nvrhi::ShaderHandle createShader(nvrhi::DeviceHandle device, FStringView shaderName, nvrhi::ShaderType type)
  {
    const auto shaderPath = efs::getDirectoryWithExecutable() / "Shaders";
    CShaderFactory shaderFactory{device, shaderPath};

    const auto entryPoint = getShaderEntryPoint(type);
    const auto name       = FString{shaderName};
    auto result           = shaderFactory.createShader(name.data(), entryPoint.c_str(), nullptr, type);
    CHECK(result != nullptr)
    return result;
  }

  export nvrhi::BindingLayoutHandle createBindingLayout(
      nvrhi::DeviceHandle,
      const CRenderResourceManager&,
      const CRenderPassDesc&);

  export nvrhi::BindingSetHandle createBindingSet(
      nvrhi::DeviceHandle,
      const CRenderResourceManager&,
      nvrhi::BindingLayoutHandle,
      const CRenderPassDesc&);

  export nvrhi::ComputePipelineHandle createComputePipeline(
      nvrhi::DeviceHandle device,
      nvrhi::BindingLayoutHandle layout,
      const CRenderPassDesc& desc)
  {
    auto psoDesc = nvrhi::ComputePipelineDesc{}
                   .setComputeShader(createShader(device, desc.mainShaderName(), nvrhi::ShaderType::Compute))
                   .addBindingLayout(layout);

    auto result = device->createComputePipeline(psoDesc);
    CHECK(result != nullptr)
    return result;
  }

  export nvrhi::MeshletPipelineHandle createMeshletPipeline(
      nvrhi::DeviceHandle device,
      nvrhi::BindingLayoutHandle layout,
      const CRenderPassDesc& desc,
      const nvrhi::FramebufferInfo& fbInfo,
      nvrhi::RenderState renderState)
  {
    auto psoDesc = nvrhi::MeshletPipelineDesc{}
                   .setMeshShader(createShader(device, desc.mainShaderName(), nvrhi::ShaderType::Mesh))
                   .setPixelShader(createShader(device, desc.pixelShaderName().value(), nvrhi::ShaderType::Pixel))
                   .addBindingLayout(layout)
                   .setPrimType(nvrhi::PrimitiveType::TriangleList);

    psoDesc.renderState = renderState;

    auto result = device->createMeshletPipeline(psoDesc, fbInfo);
    CHECK(result != nullptr)
    return result;
  }

  export nvrhi::GraphicsPipelineHandle createGraphicPipeline(
      nvrhi::DeviceHandle device,
      nvrhi::BindingLayoutHandle layout,
      const CRenderPassDesc& desc,
      const nvrhi::FramebufferInfo& fbInfo,
      nvrhi::RenderState renderState)
  {
    auto psoDesc = nvrhi::GraphicsPipelineDesc{}
                   .setVertexShader(createShader(device, desc.mainShaderName(), nvrhi::ShaderType::Vertex))
                   .setPixelShader(createShader(device, desc.pixelShaderName().value(), nvrhi::ShaderType::Pixel))
                   .addBindingLayout(layout)
                   .setPrimType(nvrhi::PrimitiveType::TriangleList);

    psoDesc.renderState = renderState;

    auto result = device->createGraphicsPipeline(psoDesc, fbInfo);
    CHECK(result != nullptr)
    return result;
  }

  struct BindingSlots
  {
    uint32 cb      = 0;
    uint32 srv     = 0;
    uint32 uav     = 0;
    uint32 sampler = 0;
  };

  template <typename TBindingItem>
    requires std::is_same_v<TBindingItem, nvrhi::BindingSetItem> || std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>
  TBindingItem getBindingItem(const ResourceDesc& resourceDesc, BindingSlots& slots, const CRenderResourceManager& resources)
  {
    switch (resourceDesc.slotType)
    {
      case EResourceSlotType::ConstantBuffer:
      {
        switch (resourceDesc.type)
        {
          case EResourceType::ConstantBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::ConstantBuffer(slots.cb++, resources.getBuffer(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::ConstantBuffer(slots.cb++);
            else
              BROKEN_INVARIANT("Not implemented")
          }
          case EResourceType::PushConstants:
          {
            if (resourceDesc.size > 0)
            {
              if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
                return nvrhi::BindingSetItem::PushConstants(slots.cb++, resourceDesc.size);
              else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
                return nvrhi::BindingLayoutItem::PushConstants(slots.cb++, resourceDesc.size);
              else
                BROKEN_INVARIANT("Not implemented")
            }
            BROKEN_INVARIANT("Size of push constants must be greater than zero.")
          }
          case EResourceType::Texture:
          case EResourceType::Sampler:
          case EResourceType::RawBuffer:
          case EResourceType::StructuredBuffer:
            BROKEN_INVARIANT("These types of resources cannot be connected to the Constant Buffers slot")
          default:
            BROKEN_INVARIANT("Not implemented")
        }
      }
      case EResourceSlotType::ShaderResource:
      {
        switch (resourceDesc.type)
        {
          case EResourceType::RawBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::RawBuffer_SRV(slots.srv++, resources.getBuffer(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::RawBuffer_SRV(slots.srv++);
            else
              BROKEN_INVARIANT("Not implemented")
          }
          case EResourceType::StructuredBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::StructuredBuffer_SRV(slots.srv++, resources.getBuffer(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::StructuredBuffer_SRV(slots.srv++);
            else
              BROKEN_INVARIANT("Not implemented")
          }
          case EResourceType::Texture:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::Texture_SRV(slots.srv++, resources.getTexture(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::Texture_SRV(slots.srv++);
            else
              BROKEN_INVARIANT("Not implemented")
          }
          case EResourceType::Sampler:
          case EResourceType::ConstantBuffer:
          case EResourceType::PushConstants:
            BROKEN_INVARIANT("These types of resources cannot be connected to the Srv slot")
          default:
            BROKEN_INVARIANT("Not implemented")
        }
      }
      case EResourceSlotType::UnorderedAccess:
      {
        switch (resourceDesc.type)
        {
          case EResourceType::RawBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::RawBuffer_UAV(slots.uav++, resources.getBuffer(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::RawBuffer_UAV(slots.uav++);
            else
              BROKEN_INVARIANT("Not implemented")
          }
          case EResourceType::StructuredBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::StructuredBuffer_UAV(slots.uav++, resources.getBuffer(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::StructuredBuffer_UAV(slots.uav++);
            else
              BROKEN_INVARIANT("Not implemented")
          }
          case EResourceType::Texture:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::Texture_UAV(slots.uav++, resources.getTexture(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::Texture_UAV(slots.uav++);
            else
              BROKEN_INVARIANT("Not implemented")
          }
          case EResourceType::Sampler:
          case EResourceType::ConstantBuffer:
          case EResourceType::PushConstants:
            BROKEN_INVARIANT("These types of resources cannot be connected to the Uav slot")
          default:
            BROKEN_INVARIANT("Not implemented")
        }
      }
      case EResourceSlotType::Sampler:
      {
        switch (resourceDesc.type)
        {
          case EResourceType::Sampler:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::Sampler(slots.sampler++, resources.getSampler(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::Sampler(slots.sampler++);
            else
              BROKEN_INVARIANT("Not implemented")
          }
          case EResourceType::RawBuffer:
          case EResourceType::StructuredBuffer:
          case EResourceType::Texture:
          case EResourceType::ConstantBuffer:
          case EResourceType::PushConstants:
            BROKEN_INVARIANT("These types of resources cannot be connected to the Sampler slot")
          default:
            BROKEN_INVARIANT("Not implemented")
        }
      }
      default:
        BROKEN_INVARIANT("Not implemented")
    }
  }

  nvrhi::ShaderType getShaderVisibilityByPassType(ERenderPassType type)
  {
    switch (type)
    {
      case ERenderPassType::Compute:
        return nvrhi::ShaderType::Compute;
      case ERenderPassType::Mesh:
        return nvrhi::ShaderType::Mesh | nvrhi::ShaderType::Pixel;
      case ERenderPassType::Graphics:
        return nvrhi::ShaderType::Vertex | nvrhi::ShaderType::Pixel;
      default: BROKEN_INVARIANT("Not implemented")
    }
  }

  nvrhi::BindingLayoutHandle createBindingLayout(
      nvrhi::DeviceHandle device,
      const CRenderResourceManager& resources,
      const CRenderPassDesc& desc)
  {
    BindingSlots slots{};

    const auto visibility = getShaderVisibilityByPassType(desc.type());
    auto layoutDesc       = nvrhi::BindingLayoutDesc{}.setVisibility(visibility);
    
    for (const auto& resourceDesc : desc.resources())
      layoutDesc.addItem(getBindingItem<nvrhi::BindingLayoutItem>(resourceDesc, slots, resources));

    auto result = device->createBindingLayout(layoutDesc);
    CHECK(result != nullptr)
    return result;
  }

  nvrhi::BindingSetHandle createBindingSet(
      nvrhi::DeviceHandle device,
      const CRenderResourceManager& resources,
      nvrhi::BindingLayoutHandle layout,
      const CRenderPassDesc& desc)
  {
    BindingSlots slots{};

    auto setDesc = nvrhi::BindingSetDesc{};
    
    for (const auto& resourceDesc : desc.resources())
      setDesc.addItem(getBindingItem<nvrhi::BindingSetItem>(resourceDesc, slots, resources));

    auto result = device->createBindingSet(setDesc, layout);
    CHECK(result != nullptr)
    return result;
  }
}