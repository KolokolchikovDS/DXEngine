module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
module Engine.Graphics.RenderPassBuilderUtils;

import Engine.Graphics.ShaderFactory;


namespace
{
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
      default: NOT_IMPLEMENTED()
    }
  }

  nvrhi::ShaderHandle createShader(gfx::CShaderFactory& shaderFactory, FString shaderName, nvrhi::ShaderType type)
  {
    const auto entryPoint = getShaderEntryPoint(type);
    const auto name       = std::move(shaderName);
    auto result           = shaderFactory.createShader(name.data(), entryPoint.c_str(), nullptr, type);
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

  using namespace gfx;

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
              return nvrhi::BindingSetItem::ConstantBuffer(slots.cb++, resources.bufferHandle(resourceDesc.buffer));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::ConstantBuffer(slots.cb++);
            else
              NOT_IMPLEMENTED()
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
                NOT_IMPLEMENTED()
            }
            BROKEN_INVARIANT("Size of push constants must be greater than zero.")
          }
          case EResourceType::Texture:
          case EResourceType::Sampler:
          case EResourceType::RawBuffer:
          case EResourceType::StructuredBuffer:
          case EResourceType::AccelStruct:
            BROKEN_INVARIANT("These types of resources cannot be connected to the Constant Buffers slot")
          default:
            NOT_IMPLEMENTED()
        }
      }
      case EResourceSlotType::ShaderResource:
      {
        switch (resourceDesc.type)
        {
          case EResourceType::RawBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::RawBuffer_SRV(slots.srv++, resources.bufferHandle(resourceDesc.buffer));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::RawBuffer_SRV(slots.srv++);
            else
              NOT_IMPLEMENTED()
          }
          case EResourceType::StructuredBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::StructuredBuffer_SRV(slots.srv++, resources.bufferHandle(resourceDesc.buffer));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::StructuredBuffer_SRV(slots.srv++);
            else
              NOT_IMPLEMENTED()
          }
          case EResourceType::Texture:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
            {
              auto textureHandle = resourceDesc.prevFrame ? resources.textureHandlePrev(resourceDesc.texture)
                                                          : resources.textureHandle(resourceDesc.texture);
              if (resourceDesc.mipSlice == c_allMips)
                return nvrhi::BindingSetItem::Texture_SRV(slots.srv++, textureHandle);
              const nvrhi::TextureSubresourceSet mipSlice{resourceDesc.mipSlice, 1, 0, resourceDesc.arraySlices};
              return nvrhi::BindingSetItem::Texture_SRV(slots.srv++, textureHandle, nvrhi::Format::UNKNOWN, mipSlice);
            }
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::Texture_SRV(slots.srv++);
            else
              NOT_IMPLEMENTED()
          }
          case EResourceType::AccelStruct:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::RayTracingAccelStruct(slots.srv++, resources.accelStructHandle(resourceDesc.accelStruct));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::RayTracingAccelStruct(slots.srv++);
            else
              NOT_IMPLEMENTED()
          }
          case EResourceType::Sampler:
          case EResourceType::ConstantBuffer:
          case EResourceType::PushConstants:
            BROKEN_INVARIANT("These types of resources cannot be connected to the Srv slot")
          default:
            NOT_IMPLEMENTED()
        }
      }
      case EResourceSlotType::UnorderedAccess:
      {
        switch (resourceDesc.type)
        {
          case EResourceType::RawBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::RawBuffer_UAV(slots.uav++, resources.bufferHandle(resourceDesc.buffer));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::RawBuffer_UAV(slots.uav++);
            else
              NOT_IMPLEMENTED()
          }
          case EResourceType::StructuredBuffer:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::StructuredBuffer_UAV(slots.uav++, resources.bufferHandle(resourceDesc.buffer));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::StructuredBuffer_UAV(slots.uav++);
            else
              NOT_IMPLEMENTED()
          }
          case EResourceType::Texture:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
            {
              auto textureHandle = resources.textureHandle(resourceDesc.texture);
              if (resourceDesc.mipSlice == c_allMips)
                return nvrhi::BindingSetItem::Texture_UAV(slots.uav++, textureHandle);
              const nvrhi::TextureSubresourceSet mipSlice{resourceDesc.mipSlice, 1, 0, resourceDesc.arraySlices};
              return nvrhi::BindingSetItem::Texture_UAV(slots.uav++, textureHandle, nvrhi::Format::UNKNOWN, mipSlice);
            }
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::Texture_UAV(slots.uav++);
            else
              NOT_IMPLEMENTED()
          }
          case EResourceType::Sampler:
          case EResourceType::ConstantBuffer:
          case EResourceType::PushConstants:
          case EResourceType::AccelStruct:
            BROKEN_INVARIANT("These types of resources cannot be connected to the Uav slot")
          default:
            NOT_IMPLEMENTED()
        }
      }
      case EResourceSlotType::Sampler:
      {
        switch (resourceDesc.type)
        {
          case EResourceType::Sampler:
          {
            if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingSetItem>)
              return nvrhi::BindingSetItem::Sampler(slots.sampler++, resources.samplerHandle(resourceDesc.sampler));
            else if constexpr (std::is_same_v<TBindingItem, nvrhi::BindingLayoutItem>)
              return nvrhi::BindingLayoutItem::Sampler(slots.sampler++);
            else
              NOT_IMPLEMENTED()
          }
          case EResourceType::RawBuffer:
          case EResourceType::StructuredBuffer:
          case EResourceType::Texture:
          case EResourceType::ConstantBuffer:
          case EResourceType::PushConstants:
          case EResourceType::AccelStruct:
            BROKEN_INVARIANT("These types of resources cannot be connected to the Sampler slot")
          default:
            NOT_IMPLEMENTED()
        }
      }
      default:
        NOT_IMPLEMENTED()
    }
  }

  nvrhi::ShaderType getShaderVisibilityByPassType(ERenderPassType type)
  {
    switch (type)
    {
      case ERenderPassType::None:
        return nvrhi::ShaderType::None;
      case ERenderPassType::Compute:
        return nvrhi::ShaderType::Compute;
      case ERenderPassType::Meshlet:
        return nvrhi::ShaderType::Mesh | nvrhi::ShaderType::Pixel;
      case ERenderPassType::Graphics:
        return nvrhi::ShaderType::Vertex | nvrhi::ShaderType::Pixel;
      default: NOT_IMPLEMENTED()
    }
  }
}

nvrhi::BindingLayoutHandle gfx::createBindingLayout(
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

nvrhi::BindingSetHandle gfx::createBindingSet(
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

nvrhi::ComputePipelineHandle gfx::createComputePipeline(
    nvrhi::DeviceHandle device,
    nvrhi::BindingLayoutHandle layout,
    const CRenderPassDesc& desc,
    CShaderFactory& shaderFactory,
    nvrhi::BindingLayoutHandle bindlessLayout)
{
  auto psoDesc = nvrhi::ComputePipelineDesc{}
                 .setComputeShader(createShader(shaderFactory, desc.shaderName(), nvrhi::ShaderType::Compute))
                 .addBindingLayout(layout);

  if (bindlessLayout)
    psoDesc.addBindingLayout(bindlessLayout);

  auto result = device->createComputePipeline(psoDesc);
  CHECK(result != nullptr)
  return result;
}

nvrhi::MeshletPipelineHandle gfx::createMeshletPipeline(
    nvrhi::DeviceHandle device,
    nvrhi::BindingLayoutHandle layout,
    const CRenderPassDesc& desc,
    const nvrhi::FramebufferInfo& fbInfo,
    const nvrhi::RenderState& renderState,
    CShaderFactory& shaderFactory,
    nvrhi::BindingLayoutHandle bindlessLayout)
{
  auto psoDesc = nvrhi::MeshletPipelineDesc{}
                 .setMeshShader(createShader(shaderFactory, desc.shaderName(), nvrhi::ShaderType::Mesh))
                 .setPixelShader(createShader(shaderFactory, desc.shaderName(), nvrhi::ShaderType::Pixel))
                 .addBindingLayout(layout)
                 .setPrimType(nvrhi::PrimitiveType::TriangleList);

  if (bindlessLayout)
    psoDesc.addBindingLayout(bindlessLayout);

  psoDesc.renderState = renderState;

  auto result = device->createMeshletPipeline(psoDesc, fbInfo);
  CHECK(result != nullptr)
  return result;
}

nvrhi::GraphicsPipelineHandle gfx::createGraphicPipeline(
    nvrhi::DeviceHandle device,
    nvrhi::BindingLayoutHandle layout,
    const CRenderPassDesc& desc,
    const nvrhi::FramebufferInfo& fbInfo,
    const nvrhi::RenderState& renderState,
    CShaderFactory& shaderFactory,
    nvrhi::BindingLayoutHandle bindlessLayout)
{
  auto psoDesc = nvrhi::GraphicsPipelineDesc{}
                 .setVertexShader(createShader(shaderFactory, desc.shaderName(), nvrhi::ShaderType::Vertex))
                 .setPixelShader(createShader(shaderFactory, desc.shaderName(), nvrhi::ShaderType::Pixel))
                 .addBindingLayout(layout)
                 .setPrimType(desc.primitiveType());

  if (bindlessLayout)
    psoDesc.addBindingLayout(bindlessLayout);

  psoDesc.renderState = renderState;

  auto result = device->createGraphicsPipeline(psoDesc, fbInfo);
  CHECK(result != nullptr)
  return result;
}