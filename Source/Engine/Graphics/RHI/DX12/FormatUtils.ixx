module;
#include <dxgiformat.h>
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RHI.DX12.FormatUtils;

import Engine.Foundation.CoreTypes;


namespace dx12
{
  export nvrhi::Format dxgiFormatToNvrhiFormat(uint32 dxgiFormat)
  {
    switch (static_cast<DXGI_FORMAT>(dxgiFormat))
    {
      case DXGI_FORMAT_R8G8B8A8_UNORM: return nvrhi::Format::RGBA8_UNORM;
      case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return nvrhi::Format::SRGBA8_UNORM;
      case DXGI_FORMAT_B8G8R8A8_UNORM: return nvrhi::Format::BGRA8_UNORM;
      case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return nvrhi::Format::SBGRA8_UNORM;
      case DXGI_FORMAT_B8G8R8X8_UNORM: return nvrhi::Format::BGRX8_UNORM;
      case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB: return nvrhi::Format::SBGRX8_UNORM;
      case DXGI_FORMAT_R8_UNORM: return nvrhi::Format::R8_UNORM;
      case DXGI_FORMAT_R8_SNORM: return nvrhi::Format::R8_SNORM;
      case DXGI_FORMAT_R16_UNORM: return nvrhi::Format::R16_UNORM;
      case DXGI_FORMAT_R16G16_FLOAT: return nvrhi::Format::RG16_FLOAT;
      case DXGI_FORMAT_R16G16B16A16_FLOAT: return nvrhi::Format::RGBA16_FLOAT;
      case DXGI_FORMAT_R32_FLOAT: return nvrhi::Format::R32_FLOAT;
      case DXGI_FORMAT_R32G32_FLOAT: return nvrhi::Format::RG32_FLOAT;
      case DXGI_FORMAT_R32G32B32A32_FLOAT: return nvrhi::Format::RGBA32_FLOAT;
      case DXGI_FORMAT_R10G10B10A2_UNORM: return nvrhi::Format::R10G10B10A2_UNORM;
      case DXGI_FORMAT_R11G11B10_FLOAT: return nvrhi::Format::R11G11B10_FLOAT;
      case DXGI_FORMAT_BC1_UNORM: return nvrhi::Format::BC1_UNORM;
      case DXGI_FORMAT_BC1_UNORM_SRGB: return nvrhi::Format::BC1_UNORM_SRGB;
      case DXGI_FORMAT_BC2_UNORM: return nvrhi::Format::BC2_UNORM;
      case DXGI_FORMAT_BC2_UNORM_SRGB: return nvrhi::Format::BC2_UNORM_SRGB;
      case DXGI_FORMAT_BC3_UNORM: return nvrhi::Format::BC3_UNORM;
      case DXGI_FORMAT_BC3_UNORM_SRGB: return nvrhi::Format::BC3_UNORM_SRGB;
      case DXGI_FORMAT_BC4_UNORM: return nvrhi::Format::BC4_UNORM;
      case DXGI_FORMAT_BC4_SNORM: return nvrhi::Format::BC4_SNORM;
      case DXGI_FORMAT_BC5_UNORM: return nvrhi::Format::BC5_UNORM;
      case DXGI_FORMAT_BC5_SNORM: return nvrhi::Format::BC5_SNORM;
      case DXGI_FORMAT_BC7_UNORM: return nvrhi::Format::BC7_UNORM;
      case DXGI_FORMAT_BC7_UNORM_SRGB: return nvrhi::Format::BC7_UNORM_SRGB;
      default: return nvrhi::Format::UNKNOWN;
    }
  }
}