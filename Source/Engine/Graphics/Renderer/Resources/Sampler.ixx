module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.Sampler;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export enum class ESampler
  {
    PointClamp,
    PointWrap,
    LinearClamp,
    LinearWrap,
    AnisotropicClamp,
    AnisotropicWrap,
    Shadow
  };
  
  nvrhi::SamplerHandle createSampler(nvrhi::IDevice* device, ESampler sampler)
  {
    nvrhi::SamplerDesc desc;

    switch (sampler)
    {
      case ESampler::PointClamp:
        desc.setAllFilters(false);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESampler::PointWrap:
        desc.setAllFilters(false);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESampler::LinearClamp:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESampler::LinearWrap:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESampler::AnisotropicClamp:
        desc.setAllFilters(true);
        desc.setMaxAnisotropy(16.f);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESampler::AnisotropicWrap:
        desc.setAllFilters(true);
        desc.setMaxAnisotropy(16.f);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESampler::Shadow:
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
      auto samplerCreator = [&](ESampler sampler) { m_samplers.emplace(sampler, createSampler(device, sampler)); };
      
      samplerCreator(ESampler::PointClamp);
      samplerCreator(ESampler::PointWrap);
      samplerCreator(ESampler::LinearClamp);
      samplerCreator(ESampler::LinearWrap);
      samplerCreator(ESampler::AnisotropicClamp);
      samplerCreator(ESampler::AnisotropicWrap);
      samplerCreator(ESampler::Shadow);
    }

    nvrhi::SamplerHandle get(ESampler preset) const noexcept
    {
      return m_samplers.at(preset);
    }

    nvrhi::SamplerHandle operator[](ESampler preset) const noexcept
    {
      return get(preset);
    }

  private:
    FHashFlatMap<ESampler, nvrhi::SamplerHandle> m_samplers;
  };
}
