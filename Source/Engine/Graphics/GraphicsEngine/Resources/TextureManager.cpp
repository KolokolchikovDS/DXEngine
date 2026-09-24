module;
#include <nvrhi/nvrhi.h>
#include "Shared/SharedRenderTypes.h"
#include "Shared/EngineSettings.h"
#include <Core/CheckMacros.h>
#include <algorithm>
module Engine.Graphics.TextureManager;

import Engine.Graphics.Rtxdi;
import Engine.Graphics.Ddgi;
import Engine.Foundation.Logger;


namespace
{
  void tryEmplaceTexture(FHashFlatMap<gfx::ETextureInstance, gfx::CTexture>& textures, gfx::ETextureInstance key, gfx::CTexture texture)
  {
    auto [_, result] = textures.try_emplace(key, std::move(texture));
    CHECK_MSG(result, "Texture key has already been added")
  }
}

gfx::CTextureManager::CTextureManager(nvrhi::DeviceHandle device, const dx12::CD3D12FrameManager& frameManager)
  : m_device{device},
    m_frameManager{frameManager}
{
  auto textureInserter = [this](ETextureInstance key, gfx::CTexture texture)
  {
    tryEmplaceTexture(m_textures, key, std::move(texture));
  };

  auto textureCreator = [this](const nvrhi::TextureDesc& desc, size_t numTextures = 1)
  {
    return CTexture(m_device, desc, numTextures);
  };

  const auto& window = m_frameManager.currentFrameBufferDimensions();

  const auto msaaTextTextureDesc = renderTargetMsaaDesc(window.width, window.height, 4, nvrhi::Format::SRGBA8_UNORM, "Text MSAA Target");
  textureInserter(ETextureInstance::ScreenSpaceTextMsaa, textureCreator(msaaTextTextureDesc));

  auto textResolveTextureDesc = msaaTextTextureDesc;
  textResolveTextureDesc.dimension          = nvrhi::TextureDimension::Texture2D;
  textResolveTextureDesc.sampleCount        = 1;
  textResolveTextureDesc.debugName          = "Render Text Texture (Resolved)";
  textResolveTextureDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::ShaderResource);
  textureInserter(ETextureInstance::ScreenSpaceTextResolveTexture, textureCreator(textResolveTextureDesc));

  // Previous frame's SSAO, sampled by the scene draws. Display-sized to cover any
  // render size (sampling is uv-relative); first/resized frame reads stale data.
  auto ssaoHistoryDesc = nvrhi::TextureDesc{};
  ssaoHistoryDesc.width            = static_cast<uint32>(window.width);
  ssaoHistoryDesc.height           = static_cast<uint32>(window.height);
  // R16_UNORM: AO values live in a narrow 0.85-1.0 band; 8-bit quantization
  // shows as horizontal banding on smooth gradients (floor).
  ssaoHistoryDesc.format           = nvrhi::Format::R16_UNORM;
  ssaoHistoryDesc.debugName        = "SsaoHistory";
  ssaoHistoryDesc.isRenderTarget   = false;
  ssaoHistoryDesc.isUAV            = true;
  ssaoHistoryDesc.clearValue       = nvrhi::Color(1.0f, 0.0f, 0.0f, 0.0f);
  ssaoHistoryDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  ssaoHistoryDesc.keepInitialState = true;
  textureInserter(ETextureInstance::SsaoHistory, textureCreator(ssaoHistoryDesc));

  // XeGTAO working set (render-sized, see resizeRenderTextures). The depth
  // pyramid carries 5 mips addressed individually by the prefilter pass.
  auto xegtaoDepthDesc = nvrhi::TextureDesc{};
  xegtaoDepthDesc.width            = static_cast<uint32>(window.width);
  xegtaoDepthDesc.height           = static_cast<uint32>(window.height);
  xegtaoDepthDesc.mipLevels        = 5;
  xegtaoDepthDesc.format           = nvrhi::Format::R16_FLOAT;
  xegtaoDepthDesc.debugName        = "XegtaoDepth";
  xegtaoDepthDesc.isRenderTarget   = false;
  xegtaoDepthDesc.isUAV            = true;
  xegtaoDepthDesc.clearValue       = nvrhi::Color(0.0f);
  xegtaoDepthDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  xegtaoDepthDesc.keepInitialState = true;
  textureInserter(ETextureInstance::XegtaoDepth, textureCreator(xegtaoDepthDesc));

  auto makeXegtaoFlatDesc = [&](ETextureInstance instance, const char* name, nvrhi::Format format)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = static_cast<uint32>(window.width);
    desc.height           = static_cast<uint32>(window.height);
    desc.format           = format;
    desc.debugName        = name;
    desc.isRenderTarget   = false;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    textureInserter(instance, textureCreator(desc));
  };
  // Packed AO terms (R8 uint; intermediates hold visibility / 1.5, the last
  // denoise pass divides out the packing scale so the final is visibility).
  makeXegtaoFlatDesc(ETextureInstance::XegtaoAO, "XegtaoAO", nvrhi::Format::R8_UINT);
  makeXegtaoFlatDesc(ETextureInstance::XegtaoAOPong, "XegtaoAOPong", nvrhi::Format::R8_UINT);
  // Packed depth edges for the denoiser.
  makeXegtaoFlatDesc(ETextureInstance::XegtaoEdges, "XegtaoEdges", nvrhi::Format::R8_UNORM);

  // Procedural atmosphere lookup tables. Both hold smooth transfer functions that are sampled
  // bilinearly, so half floats carry them; they are built on the GPU (see AtmospherePass) and
  // never come from an asset.
  auto makeAtmosphereLutDesc = [](const char* name, uint32 width, uint32 height)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = width;
    desc.height           = height;
    desc.format           = nvrhi::Format::RGBA16_FLOAT;
    desc.debugName        = name;
    desc.isRenderTarget   = false;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    return desc;
  };
  textureInserter(ETextureInstance::AtmosphereTransmittance,
                  textureCreator(makeAtmosphereLutDesc("AtmosphereTransmittance", ATMOSPHERE_TRANSMITTANCE_LUT_WIDTH, ATMOSPHERE_TRANSMITTANCE_LUT_HEIGHT)));
  textureInserter(ETextureInstance::AtmosphereMultiScattering,
                  textureCreator(makeAtmosphereLutDesc("AtmosphereMultiScattering", ATMOSPHERE_MULTI_SCATTERING_LUT_SIZE, ATMOSPHERE_MULTI_SCATTERING_LUT_SIZE)));
  textureInserter(ETextureInstance::AtmosphereSkyView,
                  textureCreator(makeAtmosphereLutDesc("AtmosphereSkyView", ATMOSPHERE_SKY_VIEW_LUT_WIDTH, ATMOSPHERE_SKY_VIEW_LUT_HEIGHT)));

  // Aerial perspective volume: a small screen space grid times a quadratically spaced depth
  // range. It holds a transmittance, so the initial content is the identity.
  auto atmosphereVolumeDesc = makeAtmosphereLutDesc("AtmosphereAerialPerspective", ATMOSPHERE_AERIAL_PERSPECTIVE_SIZE, ATMOSPHERE_AERIAL_PERSPECTIVE_SIZE);
  atmosphereVolumeDesc.dimension  = nvrhi::TextureDimension::Texture3D;
  atmosphereVolumeDesc.depth      = ATMOSPHERE_AERIAL_PERSPECTIVE_SIZE;
  atmosphereVolumeDesc.clearValue = nvrhi::Color(0.0f, 0.0f, 0.0f, 1.0f);
  textureInserter(ETextureInstance::AtmosphereAerialPerspective, textureCreator(atmosphereVolumeDesc));

  // Cloud noise, generated once on the GPU like the atmosphere tables: three dimensional noises
  // sampled with a wrapping address mode, so the field tiles over world space.
  auto makeCloudNoiseDesc = [](const char* name, uint32 size)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.dimension        = nvrhi::TextureDimension::Texture3D;
    desc.width            = size;
    desc.height           = size;
    desc.depth            = size;
    desc.format           = nvrhi::Format::RGBA8_UNORM;
    desc.debugName        = name;
    desc.isRenderTarget   = false;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    return desc;
  };
  textureInserter(ETextureInstance::CloudNoiseShape, textureCreator(makeCloudNoiseDesc("CloudNoiseShape", CLOUDS_NOISE_SHAPE_SIZE)));
  textureInserter(ETextureInstance::CloudNoiseDetail, textureCreator(makeCloudNoiseDesc("CloudNoiseDetail", CLOUDS_NOISE_DETAIL_SIZE)));

  auto cloudWeatherMapDesc = nvrhi::TextureDesc{};
  cloudWeatherMapDesc.width            = CLOUDS_WEATHER_MAP_SIZE;
  cloudWeatherMapDesc.height           = CLOUDS_WEATHER_MAP_SIZE;
  cloudWeatherMapDesc.format           = nvrhi::Format::RGBA8_UNORM;
  cloudWeatherMapDesc.debugName        = "CloudWeatherMap";
  cloudWeatherMapDesc.isRenderTarget   = false;
  cloudWeatherMapDesc.isUAV            = true;
  cloudWeatherMapDesc.clearValue       = nvrhi::Color(0.0f);
  cloudWeatherMapDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  cloudWeatherMapDesc.keepInitialState = true;
  textureInserter(ETextureInstance::CloudWeatherMap, textureCreator(cloudWeatherMapDesc));

  // Cloud buffer of the march (render sized through its divisor, see resizeRenderTextures) and the
  // copy of it the next frame blends against. Their initial content is "no clouds": nothing
  // scattered and everything behind untouched.
  auto makeCloudsBufferDesc = [](const char* name, uint32 width, uint32 height)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = width;
    desc.height           = height;
    desc.format           = nvrhi::Format::RGBA16_FLOAT;
    desc.debugName        = name;
    desc.isRenderTarget   = false;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f, 0.0f, 0.0f, 1.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    return desc;
  };
  const uint32 cloudsWidth  = std::max(1u, static_cast<uint32>(window.width) / CLOUDS_RESOLUTION_DIVISOR);
  const uint32 cloudsHeight = std::max(1u, static_cast<uint32>(window.height) / CLOUDS_RESOLUTION_DIVISOR);
  textureInserter(ETextureInstance::CloudsColor, textureCreator(makeCloudsBufferDesc("CloudsColor", cloudsWidth, cloudsHeight)));
  textureInserter(ETextureInstance::CloudsHistory, textureCreator(makeCloudsBufferDesc("CloudsHistory", cloudsWidth, cloudsHeight)));

  // Cloud shadow map: world sized, not screen sized, and its content is a transmittance, so the
  // initial content is the identity - a scene with no cloud in the way is lit.
  auto cloudShadowMapDesc = nvrhi::TextureDesc{};
  cloudShadowMapDesc.width            = CLOUDS_SHADOW_MAP_SIZE;
  cloudShadowMapDesc.height           = CLOUDS_SHADOW_MAP_SIZE;
  cloudShadowMapDesc.format           = nvrhi::Format::R16_FLOAT;
  cloudShadowMapDesc.debugName        = "CloudShadowMap";
  cloudShadowMapDesc.isRenderTarget   = false;
  cloudShadowMapDesc.isUAV            = true;
  cloudShadowMapDesc.clearValue       = nvrhi::Color(1.0f);
  cloudShadowMapDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  cloudShadowMapDesc.keepInitialState = true;
  textureInserter(ETextureInstance::CloudShadowMap, textureCreator(cloudShadowMapDesc));

  // Bloom pyramid. Both chains carry BLOOM_MIPS + 1 levels: the down chain keeps the bright pass and
  // its downsamples, the up chain accumulates them plus the smallest level the down chain ends in.
  auto makeBloomDesc = [](const char* name, uint32 width, uint32 height)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = width;
    desc.height           = height;
    desc.mipLevels        = BLOOM_MIPS + 1;
    desc.format           = nvrhi::Format::RGBA16_FLOAT;
    desc.debugName        = name;
    desc.isRenderTarget   = false;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    return desc;
  };
  const uint32 bloomWidth  = std::max(1u, static_cast<uint32>(window.width) / BLOOM_RESOLUTION_DIVISOR);
  const uint32 bloomHeight = std::max(1u, static_cast<uint32>(window.height) / BLOOM_RESOLUTION_DIVISOR);
  textureInserter(ETextureInstance::BloomDown, textureCreator(makeBloomDesc("BloomDown", bloomWidth, bloomHeight)));
  textureInserter(ETextureInstance::BloomUp, textureCreator(makeBloomDesc("BloomUp", bloomWidth, bloomHeight)));

  // Copy of the opaque frame for the transmissive materials (render-sized, see resizeRenderTextures).
  // The mip chain is the roughness blur of the transmitted image.
  auto sceneColorCopyDesc = nvrhi::TextureDesc{};
  sceneColorCopyDesc.width            = static_cast<uint32>(window.width);
  sceneColorCopyDesc.height           = static_cast<uint32>(window.height);
  sceneColorCopyDesc.mipLevels        = TRANSMISSION_BACKGROUND_MIPS;
  sceneColorCopyDesc.format           = nvrhi::Format::RGBA16_FLOAT;
  sceneColorCopyDesc.debugName        = "SceneColorCopy";
  sceneColorCopyDesc.isRenderTarget   = false;
  sceneColorCopyDesc.isUAV            = true;
  sceneColorCopyDesc.clearValue       = nvrhi::Color(0.0f);
  sceneColorCopyDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  sceneColorCopyDesc.keepInitialState = true;
  textureInserter(ETextureInstance::SceneColorCopy, textureCreator(sceneColorCopyDesc));

  // Ray tracing debug view (render-sized, see resizeRenderTextures): what the traced rays of the
  // frame found, in linear HDR - the tonemap presents it as it is while its debug mode is active.
  auto rtDebugDesc = nvrhi::TextureDesc{};
  rtDebugDesc.width            = static_cast<uint32>(window.width);
  rtDebugDesc.height           = static_cast<uint32>(window.height);
  rtDebugDesc.format           = nvrhi::Format::RGBA16_FLOAT;
  rtDebugDesc.debugName        = "RtDebug";
  rtDebugDesc.isRenderTarget   = false;
  rtDebugDesc.isUAV            = true;
  rtDebugDesc.clearValue       = nvrhi::Color(0.0f);
  rtDebugDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  rtDebugDesc.keepInitialState = true;
  textureInserter(ETextureInstance::RtDebug, textureCreator(rtDebugDesc));

  // Ray traced sun shadow factor (render-sized, see resizeRenderTextures): one tracing dispatch per
  // frame writes it, the scene shading of that same frame reads it. Unorm keeps the memory small
  // while the step between neighbouring pixels stays invisible, and the clear value is "lit".
  auto rtShadowDesc = nvrhi::TextureDesc{};
  rtShadowDesc.width            = static_cast<uint32>(window.width);
  rtShadowDesc.height           = static_cast<uint32>(window.height);
  rtShadowDesc.format           = nvrhi::Format::R16_UNORM;
  rtShadowDesc.debugName        = "RtShadow";
  rtShadowDesc.isRenderTarget   = false;
  rtShadowDesc.isUAV            = true;
  rtShadowDesc.clearValue       = nvrhi::Color(1.0f);
  rtShadowDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  rtShadowDesc.keepInitialState = true;
  textureInserter(ETextureInstance::RtShadow, textureCreator(rtShadowDesc));

  // Placeholder for the resampled direct lighting: the tonemap binds it unconditionally for its
  // debug view, so the key has to resolve before the ray traced path ever runs. The first sampling
  // context replaces this 1x1 with the render-sized target (see refreshRtxdi).
  auto rtDiLightingPlaceholderDesc = nvrhi::TextureDesc{};
  rtDiLightingPlaceholderDesc.width            = 1;
  rtDiLightingPlaceholderDesc.height           = 1;
  rtDiLightingPlaceholderDesc.format           = nvrhi::Format::RGBA16_FLOAT;
  rtDiLightingPlaceholderDesc.debugName        = "RTXDI DI Lighting (placeholder)";
  rtDiLightingPlaceholderDesc.isRenderTarget   = false;
  rtDiLightingPlaceholderDesc.isUAV            = true;
  rtDiLightingPlaceholderDesc.clearValue       = nvrhi::Color(0.0f);
  rtDiLightingPlaceholderDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  rtDiLightingPlaceholderDesc.keepInitialState = true;
  textureInserter(ETextureInstance::RtDiLighting, textureCreator(rtDiLightingPlaceholderDesc));

  // The traced reflections: a placeholder until a frame renders at a size (see refreshRtReflection),
  // because the deferred shading pass names the texture in its descriptor and registers right away.
  auto rtReflectionPlaceholderDesc = nvrhi::TextureDesc{};
  rtReflectionPlaceholderDesc.width            = 1;
  rtReflectionPlaceholderDesc.height           = 1;
  rtReflectionPlaceholderDesc.format           = nvrhi::Format::RGBA16_FLOAT;
  rtReflectionPlaceholderDesc.debugName        = "RtReflection (placeholder)";
  rtReflectionPlaceholderDesc.isRenderTarget   = false;
  rtReflectionPlaceholderDesc.isUAV            = true;
  rtReflectionPlaceholderDesc.clearValue       = nvrhi::Color(0.0f);
  rtReflectionPlaceholderDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  rtReflectionPlaceholderDesc.keepInitialState = true;
  textureInserter(ETextureInstance::RtReflection, textureCreator(rtReflectionPlaceholderDesc));

  // The traced ambient occlusion: a placeholder until a frame renders at a size (see refreshRtAO).
  auto rtAOPlaceholderDesc = nvrhi::TextureDesc{};
  rtAOPlaceholderDesc.width            = 1;
  rtAOPlaceholderDesc.height           = 1;
  rtAOPlaceholderDesc.format           = nvrhi::Format::R16_FLOAT;
  rtAOPlaceholderDesc.debugName        = "RtAO (placeholder)";
  rtAOPlaceholderDesc.isRenderTarget   = false;
  rtAOPlaceholderDesc.isUAV            = true;
  rtAOPlaceholderDesc.clearValue       = nvrhi::Color(1.0f);
  rtAOPlaceholderDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  rtAOPlaceholderDesc.keepInitialState = true;
  textureInserter(ETextureInstance::RtAO, textureCreator(rtAOPlaceholderDesc));

  // The denoised copy the shading reads: a placeholder until a frame renders at a size, like the one it
  // is filtered from.
  rtAOPlaceholderDesc.debugName = "RtAODenoised (placeholder)";
  textureInserter(ETextureInstance::RtAODenoised, textureCreator(rtAOPlaceholderDesc));

  // The history the denoise reprojects into: the occlusion and the view depth it was measured at. The
  // depth channel starts at zero, which no surface matches, so the first frames accumulate from nothing.
  auto rtAOHistoryPlaceholderDesc         = rtAOPlaceholderDesc;
  rtAOHistoryPlaceholderDesc.format       = nvrhi::Format::RG16_FLOAT;
  rtAOHistoryPlaceholderDesc.debugName    = "RtAOHistory (placeholder)";
  rtAOHistoryPlaceholderDesc.clearValue   = nvrhi::Color(1.0f, 0.0f, 0.0f, 1.0f);
  textureInserter(ETextureInstance::RtAOHistory, textureCreator(rtAOHistoryPlaceholderDesc));

  // Environment map baked from the equirectangular source. Half floats keep the HDR
  // range of the source; the radiance chain carries one mip per roughness level.
  auto makeEnvironmentCubeDesc = [](const char* name, uint32 size, uint32 mips)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.dimension        = nvrhi::TextureDimension::TextureCube;
    desc.width            = size;
    desc.height           = size;
    desc.arraySize        = 6;
    desc.mipLevels        = mips;
    desc.format           = nvrhi::Format::RGBA16_FLOAT;
    desc.debugName        = name;
    desc.isRenderTarget   = false;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    return desc;
  };
  textureInserter(ETextureInstance::EnvironmentBase,
                  textureCreator(makeEnvironmentCubeDesc("EnvironmentBase", ENVIRONMENT_CUBE_SIZE, 1)));
  textureInserter(ETextureInstance::EnvironmentRadiance,
                  textureCreator(makeEnvironmentCubeDesc("EnvironmentRadiance", ENVIRONMENT_CUBE_SIZE, ENVIRONMENT_CUBE_MIPS)));
  textureInserter(ETextureInstance::EnvironmentIrradiance,
                  textureCreator(makeEnvironmentCubeDesc("EnvironmentIrradiance", ENVIRONMENT_IRRADIANCE_SIZE, 1)));

  auto sunShadowDesc = nvrhi::TextureDesc{};
  sunShadowDesc.width            = SHADOW_MAP_SIZE;
  sunShadowDesc.height           = SHADOW_MAP_SIZE;
  sunShadowDesc.format           = nvrhi::Format::D32;
  sunShadowDesc.debugName        = "SunShadowMap";
  sunShadowDesc.isRenderTarget   = true;
  sunShadowDesc.isUAV            = false;
  sunShadowDesc.clearValue       = nvrhi::Color(1.0f, 0.0f, 0.0f, 0.0f);
  sunShadowDesc.initialState     = nvrhi::ResourceStates::DepthWrite;
  sunShadowDesc.keepInitialState = true;
  textureInserter(ETextureInstance::SunShadowMap, textureCreator(sunShadowDesc));

  // The meshlet depth pixel shader exports color + motion, so the shadow
  // framebuffer carries dummy targets; color writes stay masked like in CullingDepth.
  auto makeShadowDummyDesc = [](const char* name, uint32 size)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = size;
    desc.height           = size;
    desc.format           = nvrhi::Format::R8_UNORM;
    desc.debugName        = name;
    desc.isRenderTarget   = true;
    desc.isUAV            = false;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::RenderTarget;
    desc.keepInitialState = true;
    return desc;
  };
  textureInserter(ETextureInstance::SunShadowDummy0, textureCreator(makeShadowDummyDesc("SunShadowDummy0", SHADOW_MAP_SIZE)));
  textureInserter(ETextureInstance::SunShadowDummy1, textureCreator(makeShadowDummyDesc("SunShadowDummy1", SHADOW_MAP_SIZE)));

  auto sunShadowFramebufferDesc = nvrhi::FramebufferDesc{}
                                      .addColorAttachment(m_textures.at(ETextureInstance::SunShadowDummy0).handle(0))
                                      .addColorAttachment(m_textures.at(ETextureInstance::SunShadowDummy1).handle(0))
                                      .setDepthAttachment(m_textures.at(ETextureInstance::SunShadowMap).handle(0));
  m_sunShadowFramebuffer        = m_device->createFramebuffer(sunShadowFramebufferDesc);
  CHECK_MSG(m_sunShadowFramebuffer, "Failed to create sun shadow framebuffer")

  auto localShadowDesc = nvrhi::TextureDesc{};
  localShadowDesc.width            = LOCAL_SHADOW_ATLAS_SIZE;
  localShadowDesc.height           = LOCAL_SHADOW_ATLAS_SIZE;
  localShadowDesc.format           = nvrhi::Format::D32;
  localShadowDesc.debugName        = "LocalShadowAtlas";
  localShadowDesc.isRenderTarget   = true;
  localShadowDesc.isUAV            = false;
  localShadowDesc.clearValue       = nvrhi::Color(1.0f, 0.0f, 0.0f, 0.0f);
  localShadowDesc.initialState     = nvrhi::ResourceStates::DepthWrite;
  localShadowDesc.keepInitialState = true;
  textureInserter(ETextureInstance::LocalShadowAtlas, textureCreator(localShadowDesc));

  // Both depth pixel shaders export color + motion, so the atlas framebuffer
  // carries two dummy targets; writes stay masked.
  textureInserter(ETextureInstance::LocalShadowDummy0, textureCreator(makeShadowDummyDesc("LocalShadowDummy0", LOCAL_SHADOW_ATLAS_SIZE)));
  textureInserter(ETextureInstance::LocalShadowDummy1, textureCreator(makeShadowDummyDesc("LocalShadowDummy1", LOCAL_SHADOW_ATLAS_SIZE)));

  auto localShadowFramebufferDesc = nvrhi::FramebufferDesc{}
                                        .addColorAttachment(m_textures.at(ETextureInstance::LocalShadowDummy0).handle(0))
                                        .addColorAttachment(m_textures.at(ETextureInstance::LocalShadowDummy1).handle(0))
                                        .setDepthAttachment(m_textures.at(ETextureInstance::LocalShadowAtlas).handle(0));
  m_localShadowFramebuffer        = m_device->createFramebuffer(localShadowFramebufferDesc);
  CHECK_MSG(m_localShadowFramebuffer, "Failed to create local shadow framebuffer")
}

void gfx::CTextureManager::refreshRtxdi(const CRtxdiManager& rtxdi)
{
  CHECK_MSG(rtxdi.valid(), "The RTXDI sampling context has to exist before its textures are created");

  const auto& sizes = rtxdi.resourceSizes();

  // The local light PDF: one texel per light, laid out along a Z curve, and the full mip chain the
  // presampling pass descends. Float32 keeps the light fluxes readable after the box downsampling
  // steps that build the chain.
  auto pdfDesc = nvrhi::TextureDesc{};
  pdfDesc.width            = sizes.localLightPdfWidth;
  pdfDesc.height           = sizes.localLightPdfHeight;
  pdfDesc.mipLevels        = sizes.localLightPdfMipLevels;
  pdfDesc.format           = nvrhi::Format::R32_FLOAT;
  pdfDesc.debugName        = "RTXDI Local Light PDF";
  pdfDesc.isRenderTarget   = false;
  pdfDesc.isUAV            = true;
  pdfDesc.clearValue       = nvrhi::Color(0.0f);
  pdfDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  pdfDesc.keepInitialState = true;

  m_textures.insert_or_assign(ETextureInstance::RtxdiLocalLightPdf, CTexture(m_device, pdfDesc, 1));

  // The resampled direct lighting: one RGBA16_FLOAT texel per render pixel, written by the fused
  // resampling pass of the frame and read by that same frame's shading.
  auto rtDiLightingDesc = nvrhi::TextureDesc{};
  rtDiLightingDesc.width            = rtxdi.renderWidth();
  rtDiLightingDesc.height           = rtxdi.renderHeight();
  rtDiLightingDesc.format           = nvrhi::Format::RGBA16_FLOAT;
  rtDiLightingDesc.debugName        = "RTXDI DI Lighting";
  rtDiLightingDesc.isRenderTarget   = false;
  rtDiLightingDesc.isUAV            = true;
  rtDiLightingDesc.clearValue       = nvrhi::Color(0.0f);
  rtDiLightingDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  rtDiLightingDesc.keepInitialState = true;

  m_textures.insert_or_assign(ETextureInstance::RtDiLighting, CTexture(m_device, rtDiLightingDesc, 1));
}

void gfx::CTextureManager::refreshRtReflection(uint32 renderWidth, uint32 renderHeight)
{
  if (renderWidth == m_rtReflectionWidth && renderHeight == m_rtReflectionHeight)
    return;
  m_rtReflectionWidth  = renderWidth;
  m_rtReflectionHeight = renderHeight;
  logInfo("Traced term textures: the reflection texture is ",
          std::max<uint32>(renderWidth / 2, 1), " x ", std::max<uint32>(renderHeight / 2, 1));

  // Half the render size: one texel per two by two block of the target the shading samples at.
  auto desc = nvrhi::TextureDesc{};
  desc.width            = std::max<uint32>(renderWidth / 2, 1);
  desc.height           = std::max<uint32>(renderHeight / 2, 1);
  desc.format           = nvrhi::Format::RGBA16_FLOAT;
  desc.debugName        = "RtReflection";
  desc.isRenderTarget   = false;
  desc.isUAV            = true;
  desc.clearValue       = nvrhi::Color(0.0f);
  desc.initialState     = nvrhi::ResourceStates::ShaderResource;
  desc.keepInitialState = true;

  m_textures.insert_or_assign(ETextureInstance::RtReflection, CTexture(m_device, desc, 1));
}

void gfx::CTextureManager::refreshRtAO(uint32 renderWidth, uint32 renderHeight)
{
  if (renderWidth == m_rtAOWidth && renderHeight == m_rtAOHeight)
    return;
  m_rtAOWidth  = renderWidth;
  m_rtAOHeight = renderHeight;
  logInfo("Traced term textures: the occlusion texture is ",
          std::max<uint32>(renderWidth / 2, 1), " x ", std::max<uint32>(renderHeight / 2, 1));

  // Half the render size: one texel per two by two block of the target the shading samples at.
  auto desc = nvrhi::TextureDesc{};
  desc.width            = std::max<uint32>(renderWidth / 2, 1);
  desc.height           = std::max<uint32>(renderHeight / 2, 1);
  desc.format           = nvrhi::Format::R16_FLOAT;
  desc.debugName        = "RtAO";
  desc.isRenderTarget   = false;
  desc.isUAV            = true;
  // One means unoccluded: a texel the pass has not written yet must not darken anything.
  desc.clearValue       = nvrhi::Color(1.0f);
  desc.initialState     = nvrhi::ResourceStates::ShaderResource;
  desc.keepInitialState = true;

  m_textures.insert_or_assign(ETextureInstance::RtAO, CTexture(m_device, desc, 1));

  // The denoised copy the shading and the O view read: same size, same place in the chain, written by
  // the denoise pass that follows the trace (see RtAODenoise.hlsl).
  desc.debugName = "RtAODenoised";
  m_textures.insert_or_assign(ETextureInstance::RtAODenoised, CTexture(m_device, desc, 1));

  desc.format    = nvrhi::Format::RG16_FLOAT;
  desc.debugName = "RtAOHistory";
  desc.clearValue = nvrhi::Color(1.0f, 0.0f, 0.0f, 1.0f);
  m_textures.insert_or_assign(ETextureInstance::RtAOHistory, CTexture(m_device, desc, 1));
}

void gfx::CTextureManager::refreshDdgi(const CDdgiManager& ddgi)
{
  // The volume's textures, sized by the manager: the atlases hold one block per probe (8x8 texels for
  // the irradiance, 16x16 for the distance, the interior of each surrounded by the 1 texel border the
  // blending lets neighbours average into), the probes of a plane sit along x and y, the planes along z.
  auto makeAtlasDesc = [](const char* name, uint32 width, uint32 height, uint32 planes, nvrhi::Format format)
  {
    auto desc = nvrhi::TextureDesc{};
    desc.width            = width;
    desc.height           = height;
    desc.arraySize        = planes;
    desc.dimension        = nvrhi::TextureDimension::Texture2DArray;
    desc.format           = format;
    desc.isUAV            = true;
    desc.clearValue       = nvrhi::Color(0.0f);
    desc.initialState     = nvrhi::ResourceStates::ShaderResource;
    desc.keepInitialState = true;
    desc.debugName        = name;
    return desc;
  };

  m_textures.insert_or_assign(ETextureInstance::DdgiIrradiance,
                              CTexture(m_device,
                                       makeAtlasDesc("DDGI Irradiance", ddgi.irradianceWidth(), ddgi.irradianceHeight(), ddgi.planeCount(),
                                                     nvrhi::Format::RGBA16_FLOAT),
                                       1));
  m_textures.insert_or_assign(ETextureInstance::DdgiDistance,
                              CTexture(m_device,
                                       makeAtlasDesc("DDGI Distance", ddgi.distanceWidth(), ddgi.distanceHeight(), ddgi.planeCount(), nvrhi::Format::RG16_FLOAT),
                                       1));

  // The probe data carries the world space offset of a probe (zero while relocation is off) and its
  // classification state, the variability the measure classification decides with.
  m_textures.insert_or_assign(ETextureInstance::DdgiProbeData,
                              CTexture(m_device,
                                       makeAtlasDesc("DDGI Probe Data", ddgi.irradianceWidth(), ddgi.irradianceHeight(), ddgi.planeCount(),
                                                     nvrhi::Format::RGBA16_FLOAT),
                                       1));
  m_textures.insert_or_assign(ETextureInstance::DdgiProbeVariability,
                              CTexture(m_device,
                                       makeAtlasDesc("DDGI Probe Variability", ddgi.irradianceWidth(), ddgi.irradianceHeight(), ddgi.planeCount(),
                                                     nvrhi::Format::R16_FLOAT),
                                       1));

  // One texel per probe ray, radiance in rgb and the distance the ray travelled in a: the probe trace
  // writes it and the blending passes read it back.
  m_textures.insert_or_assign(ETextureInstance::DdgiProbeRayData,
                              CTexture(m_device,
                                       makeAtlasDesc("DDGI Probe Ray Data", ddgi.rayDataWidth(), ddgi.rayDataHeight(), ddgi.planeCount(),
                                                     nvrhi::Format::RGBA32_FLOAT),
                                       1));

}
