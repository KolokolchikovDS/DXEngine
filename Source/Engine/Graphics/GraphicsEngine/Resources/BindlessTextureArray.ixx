module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
#include <algorithm>
export module Engine.Graphics.BindlessTextureArray;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CBindlessTextureArray
  {
  public:
    CBindlessTextureArray() = default;

    explicit CBindlessTextureArray(nvrhi::DeviceHandle device, uint32 initialCapacity, uint32 maxCapacity, const FString& debugName);

    uint32 allocate(nvrhi::TextureHandle texture);
    uint32 count() const noexcept { return static_cast<uint32>(m_textures.size()); }

    nvrhi::DescriptorTableHandle descriptorTable() const noexcept { return m_descriptorTable; }
    nvrhi::BindingLayoutHandle layout() const noexcept { return m_bindlessLayout; }
    nvrhi::TextureHandle texture(uint32 index) const { return m_textures.at(index); }

  private:
    void grow(uint32 neededCapacity);

    nvrhi::DeviceHandle m_device;
    uint32 m_capacity = 0;
    uint32 m_maxCapacity = 0;
    nvrhi::BindingLayoutHandle m_bindlessLayout;
    nvrhi::DescriptorTableHandle m_descriptorTable;
    FVector<nvrhi::TextureHandle> m_textures;
  };

  CBindlessTextureArray::CBindlessTextureArray(nvrhi::DeviceHandle device, uint32 initialCapacity, uint32 maxCapacity, const FString& debugName)
    : m_device{device},
      m_capacity{initialCapacity},
      m_maxCapacity{maxCapacity}
  {
    CHECK_MSG(maxCapacity >= initialCapacity, "Bindless texture capacity exceeds its maximum")

    auto desc = nvrhi::BindlessLayoutDesc{}
                .setVisibility(nvrhi::ShaderType::All)
                .addRegisterSpace(nvrhi::BindingLayoutItem::Texture_SRV(1))
                .setMaxCapacity(maxCapacity);
    m_bindlessLayout = m_device->createBindlessLayout(desc);
    CHECK_MSG(m_bindlessLayout, "Failed to create bindless layout: " + debugName)

    m_descriptorTable = m_device->createDescriptorTable(m_bindlessLayout);
    CHECK_MSG(m_descriptorTable, "Failed to create descriptor table: " + debugName)

    m_device->resizeDescriptorTable(m_descriptorTable, m_capacity, false);

    m_textures.reserve(initialCapacity);
  }

  uint32 CBindlessTextureArray::allocate(nvrhi::TextureHandle texture)
  {
    const auto index = static_cast<uint32>(m_textures.size());
    if (index >= m_capacity)
      grow(index + 1);

    m_device->writeDescriptorTable(m_descriptorTable, nvrhi::BindingSetItem::Texture_SRV(index, texture));
    m_textures.push_back(std::move(texture));
    return index;
  }

  void CBindlessTextureArray::grow(uint32 neededCapacity)
  {
    auto newCapacity = std::max(neededCapacity, m_capacity * 2);
    newCapacity      = std::max(newCapacity, 16u);

    CHECK_MSG(newCapacity <= m_maxCapacity, "Material texture table is full: raise the bindless capacity")

    m_device->resizeDescriptorTable(m_descriptorTable, newCapacity, true);
    m_capacity = newCapacity;
  }
}