module;
#include <DirectXTex.h>
#include <combaseapi.h>
export module Engine.Runtime.Assets.TextureDecoder;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Logger;


namespace asset
{
  export class CTextureDecoder
  {
  public:
    CTextureDecoder() { CoInitializeEx(nullptr, COINIT_MULTITHREADED); }
    ~CTextureDecoder() { CoUninitialize(); }

    core::DecodedTextureData decode(const core::RawTextureData& raw, bool srgb) const;
  };
  
  
  core::DecodedTextureData createDecodedTexture(const DirectX::ScratchImage& scratch, const core::RawTextureData& raw, bool srgb)
  {
    core::DecodedTextureData out;
    const auto& meta = scratch.GetMetadata();

    auto format = meta.format;
    if (srgb)
      format = DirectX::MakeSRGB(format);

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
  
  core::DecodedTextureData CTextureDecoder::decode(const core::RawTextureData& raw, bool srgb) const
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
      default:
        logError("Unsupported texture encoding for decoder: ", raw.debugName);
        return {};
    }

    if (FAILED(hr))
    {
      logError("Failed to decode texture: ", raw.debugName);
      return {};
    }

    if (raw.encoding == core::EImageEncoding::PNG || raw.encoding == core::EImageEncoding::JPEG)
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

    return createDecodedTexture(scratch, raw, srgb);
  }
}