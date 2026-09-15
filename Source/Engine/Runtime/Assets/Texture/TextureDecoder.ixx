module;
#include <DirectXTex.h>
#include <combaseapi.h>
export module Engine.Runtime.Assets.TextureDecoder;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Logger;


namespace asset
{
  namespace
  {
    DXGI_FORMAT targetFormatFor(core::ETextureSemantic semantic)
    {
      switch (semantic)
      {
        case core::ETextureSemantic::BaseColor:
        case core::ETextureSemantic::Emissive:
        case core::ETextureSemantic::SpecGloss:
        case core::ETextureSemantic::SpecularColor:
          return DXGI_FORMAT_BC7_UNORM_SRGB;
        case core::ETextureSemantic::Normal:
        case core::ETextureSemantic::MetallicRoughness:
          return DXGI_FORMAT_BC5_UNORM;
        case core::ETextureSemantic::Occlusion:
          return DXGI_FORMAT_BC4_UNORM;
        // BC7 keeps the alpha channel: the specular strength lives there.
        case core::ETextureSemantic::Specular:
          return DXGI_FORMAT_BC7_UNORM;
        // The environment feeds the GPU prefilter and stays uncompressed: block compression
        // would clamp the HDR range and the equirect source is sampled at its base level.
        case core::ETextureSemantic::Environment:
          return DXGI_FORMAT_UNKNOWN;
      }
      return DXGI_FORMAT_UNKNOWN;
    }
  }

  export class CTextureDecoder
  {
  public:
    CTextureDecoder() { CoInitializeEx(nullptr, COINIT_MULTITHREADED); }
    ~CTextureDecoder() { CoUninitialize(); }

    // Dispatchers run on worker threads: WIC needs a COM apartment on the calling thread too.
    static bool initCallingThread();
    static void releaseCallingThread();

    core::DecodedTextureData decode(const core::RawTextureData& raw, core::ETextureSemantic semantic) const;
  };

  bool CTextureDecoder::initCallingThread()
  {
    return SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
  }

  void CTextureDecoder::releaseCallingThread()
  {
    CoUninitialize();
  }

  
  core::DecodedTextureData createDecodedTexture(const DirectX::ScratchImage& scratch, const core::RawTextureData& raw, DXGI_FORMAT format)
  {
    core::DecodedTextureData out;
    const auto& meta = scratch.GetMetadata();

    out.width      = static_cast<uint32>(meta.width);
    out.height     = static_cast<uint32>(meta.height);
    out.mipLevels  = static_cast<uint32>(meta.mipLevels);
    out.dxgiFormat = static_cast<uint32>(format);

    const auto* begin = reinterpret_cast<const std::byte*>(scratch.GetPixels());
    out.pixels.assign(begin, begin + scratch.GetPixelsSize());
    out.debugName = std::move(raw.debugName);
    out.valid = true;
    return out;
  }
  
  core::DecodedTextureData CTextureDecoder::decode(const core::RawTextureData& raw, core::ETextureSemantic semantic) const
  {
    if (raw.encodedBytes.empty())
      return {};

    DirectX::ScratchImage scratch;
    const auto* bytes = raw.encodedBytes.data();
    const auto  size  = raw.encodedBytes.size();

    HRESULT hr = E_FAIL;
    switch (raw.encoding)
    {
      case core::EImageEncoding::PNG:
      case core::EImageEncoding::JPEG:
        hr = DirectX::LoadFromWICMemory(bytes, size, DirectX::WIC_FLAGS_NONE, nullptr, scratch);
        break;
      case core::EImageEncoding::DDS:
        hr = DirectX::LoadFromDDSMemory(bytes, size, DirectX::DDS_FLAGS_NONE, nullptr, scratch);
        break;
      case core::EImageEncoding::TGA:
        hr = DirectX::LoadFromTGAMemory(
            reinterpret_cast<const uint8_t*>(bytes), size, DirectX::TGA_FLAGS_NONE, nullptr, scratch);
        break;
      case core::EImageEncoding::HDR:
        hr = DirectX::LoadFromHDRMemory(reinterpret_cast<const uint8_t*>(bytes), size, nullptr, scratch);
        break;
      case core::EImageEncoding::KTX2:
        logWarning("KTX2 textures need a cook-time conversion, using the fallback texture: ", raw.debugName);
        return {};
      case core::EImageEncoding::WEBP:
        logWarning("WebP textures need a cook-time conversion, using the fallback texture: ", raw.debugName);
        return {};
      default:
        // Remaining encodings (BMP, GIF, TIFF, HEIF) decode through WIC when a codec is installed.
        hr = DirectX::LoadFromWICMemory(bytes, size, DirectX::WIC_FLAGS_NONE, nullptr, scratch);
        break;
    }

    if (FAILED(hr))
    {
      logError("Failed to decode texture: ", raw.debugName);
      return {};
    }

    if (raw.encoding != core::EImageEncoding::DDS && semantic != core::ETextureSemantic::Environment &&
        scratch.GetMetadata().mipLevels == 1)
    {
      DirectX::ScratchImage mipChain;
      const auto mipResult = DirectX::GenerateMipMaps(scratch.GetImages()[0], DirectX::TEX_FILTER_LINEAR, 0, mipChain);
      if (FAILED(mipResult))
      {
        logError("Failed to generate mip chain: ", raw.debugName);
        return {};
      }
      scratch = std::move(mipChain);
    }

    auto finalFormat = scratch.GetMetadata().format;
    const auto targetFormat = targetFormatFor(semantic);
    // HDR sources are float data: block compression would clamp the range, so they stay uncompressed.
    const bool isHdr = raw.encoding == core::EImageEncoding::HDR;
    if (!isHdr && !DirectX::IsCompressed(finalFormat) && targetFormat != DXGI_FORMAT_UNKNOWN)
    {
      DirectX::ScratchImage compressed;
      auto compressFlags = DirectX::TEX_COMPRESS_DEFAULT | DirectX::TEX_COMPRESS_PARALLEL;
      if (targetFormat == DXGI_FORMAT_BC7_UNORM_SRGB)
        compressFlags |= DirectX::TEX_COMPRESS_BC7_QUICK | DirectX::TEX_COMPRESS_SRGB;

      const auto compressResult = DirectX::Compress(
          scratch.GetImages(),
          scratch.GetImageCount(),
          scratch.GetMetadata(),
          targetFormat,
          static_cast<DirectX::TEX_COMPRESS_FLAGS>(compressFlags),
          0.0f,
          compressed);
      if (SUCCEEDED(compressResult))
      {
        scratch     = std::move(compressed);
        finalFormat = targetFormat;
      }
      else
      {
        logWarning("Failed to compress texture, keeping uncompressed data: ", raw.debugName);
      }
    }

    if (semantic == core::ETextureSemantic::Environment)
    {
      // HDR sources are linear: shrink them to half floats so the upload stays small.
      if (isHdr && finalFormat == DXGI_FORMAT_R32G32B32A32_FLOAT)
      {
        DirectX::ScratchImage converted;
        const auto convertResult = DirectX::Convert(
            scratch.GetImages(), scratch.GetImageCount(), scratch.GetMetadata(),
            DXGI_FORMAT_R16G16B16A16_FLOAT, DirectX::TEX_FILTER_DEFAULT, 0.0f, converted);
        if (SUCCEEDED(convertResult))
        {
          scratch     = std::move(converted);
          finalFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
        }
        else
          logWarning("Failed to convert environment texture to half floats: ", raw.debugName);
      }
      // LDR equirect data comes sRGB-encoded from the file: tag the format instead of
      // converting the pixels, sampling then decodes to linear in hardware.
      else if (DirectX::MakeSRGB(finalFormat) != finalFormat)
        finalFormat = DirectX::MakeSRGB(finalFormat);
    }
    else if (semantic == core::ETextureSemantic::BaseColor || semantic == core::ETextureSemantic::Emissive ||
      semantic == core::ETextureSemantic::SpecGloss || semantic == core::ETextureSemantic::SpecularColor)
    {
      const auto sRGBFormat = DirectX::MakeSRGB(finalFormat);
      if (sRGBFormat != finalFormat)
      {
        DirectX::ScratchImage converted;
        const auto convertResult = DirectX::Convert(
            scratch.GetImages(),
            scratch.GetImageCount(),
            scratch.GetMetadata(),
            sRGBFormat,
            DirectX::TEX_FILTER_DEFAULT,
            0.5f,
            converted);
        if (SUCCEEDED(convertResult))
        {
          scratch     = std::move(converted);
          finalFormat = sRGBFormat;
        }
        else
          logWarning("Failed to convert texture to sRGB: ", raw.debugName);
      }
    }

    return createDecodedTexture(scratch, raw, finalFormat);
  }
}