module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.Sampler;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export enum class ESamplerInstance
  {
    Undefined,
    
    PointClamp,
    PointWrap,
    PointMirror,
    PointBorder,
    LinearClamp,
    LinearWrap,
    AnisotropicClamp,
    AnisotropicWrap,
    Shadow,
    DepthPyramidMin
  };
  
  nvrhi::SamplerHandle createSampler(nvrhi::IDevice* device, ESamplerInstance sampler)
  {
    nvrhi::SamplerDesc desc;

    switch (sampler)
    {
      case ESamplerInstance::PointClamp:
        desc.setAllFilters(false);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESamplerInstance::PointWrap:
        desc.setAllFilters(false);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESamplerInstance::PointMirror:
        desc.setAllFilters(false);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Mirror);
        break;

      case ESamplerInstance::PointBorder:
        desc.setAllFilters(false);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Border);
        desc.setBorderColor(nvrhi::Color(0.f));
        break;

      case ESamplerInstance::LinearClamp:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESamplerInstance::LinearWrap:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESamplerInstance::AnisotropicClamp:
        desc.setAllFilters(true);
        desc.setMaxAnisotropy(16.f);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        break;

      case ESamplerInstance::AnisotropicWrap:
        desc.setAllFilters(true);
        desc.setMaxAnisotropy(16.f);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
        break;

      case ESamplerInstance::Shadow:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Border);
        desc.setBorderColor(nvrhi::Color(1.f));
        desc.reductionType = nvrhi::SamplerReductionType::Comparison;
        break;

      case ESamplerInstance::DepthPyramidMin:
        desc.setAllFilters(true);
        desc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
        desc.reductionType = nvrhi::SamplerReductionType::Minimum;
        break;

      default:
        BROKEN_INVARIANT("Unknown sampler preset")
    }

    return device->createSampler(desc);
  }
  
  export class CSamplerCache
  {
  public:
    explicit CSamplerCache(nvrhi::IDevice* device)
    {
      auto samplerCreator = [&](ESamplerInstance sampler) { m_samplers.emplace(sampler, createSampler(device, sampler)); };
      
      samplerCreator(ESamplerInstance::PointClamp);
      samplerCreator(ESamplerInstance::PointWrap);
      samplerCreator(ESamplerInstance::PointMirror);
      samplerCreator(ESamplerInstance::PointBorder);
      samplerCreator(ESamplerInstance::LinearClamp);
      samplerCreator(ESamplerInstance::LinearWrap);
      samplerCreator(ESamplerInstance::AnisotropicClamp);
      samplerCreator(ESamplerInstance::AnisotropicWrap);
      samplerCreator(ESamplerInstance::Shadow);
      samplerCreator(ESamplerInstance::DepthPyramidMin);
    }

    nvrhi::SamplerHandle handle(ESamplerInstance preset) const
    {
      return m_samplers.at(preset);
    }

    nvrhi::SamplerHandle operator[](ESamplerInstance preset) const
    {
      return handle(preset);
    }

  private:
    FHashFlatMap<ESamplerInstance, nvrhi::SamplerHandle> m_samplers;
  };
}
