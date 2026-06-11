module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.Sampler;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export enum class ESamplerPreset
  {
    PointClamp,
    PointWrap,
    LinearClamp,
    LinearWrap,
    AnisotropicClamp,
    AnisotropicWrap,
    Shadow,
    
    Count
  };
  
  export inline nvrhi::SamplerHandle createSamplerFromPreset(nvrhi::IDevice* device, ESamplerPreset preset)
  {
    nvrhi::SamplerDesc desc;

    switch (preset)
    {
      case ESamplerPreset::PointClamp:
        desc.setAllFilters(false);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESamplerPreset::PointWrap:
        desc.setAllFilters(false);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESamplerPreset::LinearClamp:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESamplerPreset::LinearWrap:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESamplerPreset::AnisotropicClamp:
        desc.setAllFilters(true);
        desc.setMaxAnisotropy(16.f);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESamplerPreset::AnisotropicWrap:
        desc.setAllFilters(true);
        desc.setMaxAnisotropy(16.f);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESamplerPreset::Shadow:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Border);
        desc.setBorderColor(nvrhi::Color(1.f));
        desc.reductionType = nvrhi::SamplerReductionType::Comparison;
        break;

      default:
        BROKEN_INVARIANT("Unknown sampler preset")
    }

    return device->createSampler(desc);
  }
  
  export class CSamplerCache
  {
  public:
    CSamplerCache() = default;

    explicit CSamplerCache(nvrhi::IDevice* device)
    {
      for (uint8 i = 0; i < static_cast<uint8>(ESamplerPreset::Count); ++i)
        m_samplers[i] = createSamplerFromPreset(device, static_cast<ESamplerPreset>(i));
    }

    nvrhi::SamplerHandle get(ESamplerPreset preset) const noexcept
    {
      return m_samplers[static_cast<uint8>(preset)];
    }

    nvrhi::SamplerHandle operator[](ESamplerPreset preset) const noexcept
    {
      return get(preset);
    }

  private:
    static constexpr size_t c_count = static_cast<size_t>(ESamplerPreset::Count);
    nvrhi::SamplerHandle m_samplers[c_count] = {};
  };
}
