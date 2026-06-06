module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.RenderPassBuilder:Utils;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassDescription;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  struct BindingSlots
  {
    uint32 cb      = 0;
    uint32 srv     = 0;
    uint32 uav     = 0;
    uint32 sampler = 0;
  };

  export nvrhi::BindingLayoutHandle createBindingLayout(
      nvrhi::DeviceHandle,
      const CRenderResourceManager&,
      const CRenderPassDescriptor&,
      nvrhi::ShaderType);

  export nvrhi::BindingSetHandle createBindingSet(
      nvrhi::DeviceHandle,
      nvrhi::BindingLayoutHandle,
      const CRenderResourceManager&,
      const CRenderPassDescriptor&);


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
          }
          case EResourceType::StructuredBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::StructuredBuffer_UAV(slots.uav++, resources.getBuffer(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::StructuredBuffer_UAV(slots.uav++);
          }
          case EResourceType::Texture:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::Texture_UAV(slots.uav++, resources.getTexture(resourceDesc.resourceInstance));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::Texture_UAV(slots.uav++);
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

  nvrhi::BindingLayoutHandle createBindingLayout(
      nvrhi::DeviceHandle device,
      const CRenderResourceManager& resources,
      const CRenderPassDescriptor& desc,
      nvrhi::ShaderType visibility)
  {
    BindingSlots slots{};

    auto layoutDesc = nvrhi::BindingLayoutDesc{}.setVisibility(visibility);
    for (const auto& resourceDesc : desc.resources())
      layoutDesc.addItem(getBindingItem<nvrhi::BindingLayoutItem>(resourceDesc, slots, resources));
    return device->createBindingLayout(layoutDesc);
  }

  nvrhi::BindingSetHandle createBindingSet(
      nvrhi::DeviceHandle device,
      nvrhi::BindingLayoutHandle layout,
      const CRenderResourceManager& resources,
      const CRenderPassDescriptor& desc)
  {
    BindingSlots slots{};

    auto setDesc = nvrhi::BindingSetDesc{};
    for (const auto& resourceDesc : desc.resources())
      setDesc.addItem(getBindingItem<nvrhi::BindingSetItem>(resourceDesc, slots, resources));
    return device->createBindingSet(setDesc, layout);
  }
}