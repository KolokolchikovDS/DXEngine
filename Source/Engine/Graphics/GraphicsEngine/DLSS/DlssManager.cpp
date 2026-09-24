module;
#include <Windows.h>
#include <d3d12.h>
#include <DirectXMath.h>
#include <cmath>
#include <iterator>
#include <sl.h>
#include <sl_dlss.h>
#include <sl_dlss_d.h>
module Engine.Graphics.DLSS;

import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;

namespace
{
  constexpr char c_dlssProjectId[] = "b1c5bdc8-8865-49f5-a086-e8ed58654ad7";
  constexpr char c_engineVersion[] = "0.0.1";

  const char* resultToString(const sl::Result result)
  {
    switch (result)
    {
    case sl::Result::eOk: return "eOk";
    case sl::Result::eErrorDriverOutOfDate: return "eErrorDriverOutOfDate";
    case sl::Result::eErrorOSOutOfDate: return "eErrorOSOutOfDate";
    case sl::Result::eErrorOSDisabledHWS: return "eErrorOSDisabledHWS";
    case sl::Result::eErrorDeviceNotCreated: return "eErrorDeviceNotCreated";
    case sl::Result::eErrorNoSupportedAdapterFound: return "eErrorNoSupportedAdapterFound";
    case sl::Result::eErrorAdapterNotSupported: return "eErrorAdapterNotSupported";
    case sl::Result::eErrorNoPlugins: return "eErrorNoPlugins";
    case sl::Result::eErrorNGXFailed: return "eErrorNGXFailed";
    case sl::Result::eErrorInitNotCalled: return "eErrorInitNotCalled";
    case sl::Result::eErrorInvalidParameter: return "eErrorInvalidParameter";
    case sl::Result::eErrorFeatureFailedToLoad: return "eErrorFeatureFailedToLoad";
    case sl::Result::eErrorFeatureNotSupported: return "eErrorFeatureNotSupported";
    case sl::Result::eErrorMissingConstants: return "eErrorMissingConstants";
    case sl::Result::eErrorMissingInputParameter: return "eErrorMissingInputParameter";
    case sl::Result::eErrorMissingResourceState: return "eErrorMissingResourceState";
    default: return "Unknown";
    }
  }

  void onSlLogMessage(sl::LogType logType, const char* message)
  {
    switch (logType)
    {
    case sl::LogType::eInfo: logInfo("DLSS: ", message); break;
    case sl::LogType::eWarn: logWarning("DLSS: ", message); break;
    case sl::LogType::eError: logError("DLSS: ", message); break;
    default: break;
    }
  }

  sl::DLSSMode toSlMode(gfx::EDlssMode mode)
  {
    switch (mode)
    {
    case gfx::EDlssMode::Off: return sl::DLSSMode::eOff;
    case gfx::EDlssMode::DLAA: return sl::DLSSMode::eDLAA;
    case gfx::EDlssMode::UltraQuality: return sl::DLSSMode::eUltraQuality;
    case gfx::EDlssMode::Quality: return sl::DLSSMode::eMaxQuality;
    case gfx::EDlssMode::Balanced: return sl::DLSSMode::eBalanced;
    case gfx::EDlssMode::MaxPerformance: return sl::DLSSMode::eMaxPerformance;
    case gfx::EDlssMode::UltraPerformance: return sl::DLSSMode::eUltraPerformance;
    default: return sl::DLSSMode::eOff;
    }
  }

  double halton(uint32 index, uint32 base)
  {
    double fraction = 1.0;
    double result   = 0.0;
    while (index > 0)
    {
      fraction /= static_cast<double>(base);
      result += fraction * static_cast<double>(index % base);
      index /= base;
    }
    return result;
  }

  void copyMatrixRows(const Matrix& rowMajor, sl::float4x4& out)
  {
    const DirectX::XMVECTOR rows[] = {rowMajor.row0(), rowMajor.row1(), rowMajor.row2(), rowMajor.row3()};
    for (uint32 idx = 0; idx < 4; ++idx)
    {
      out.row[idx] = sl::float4{
          DirectX::XMVectorGetX(rows[idx]),
          DirectX::XMVectorGetY(rows[idx]),
          DirectX::XMVectorGetZ(rows[idx]),
          DirectX::XMVectorGetW(rows[idx])};
    }
  }

  void fillCameraConstants(sl::Constants& constants, const Matrix& view, const Matrix& proj, const Matrix& prevViewProj)
  {
    using namespace DirectX;
    // Engine matrices are stored transposed for HLSL column-major packing; Streamline
    // wants row-major matrices, so transpose back to logical form first.
    const Matrix viewLogical = view.transpose();
    const Matrix projLogical = proj.transpose();
    const Matrix invProj     = projLogical.inverse();
    const Matrix invView     = viewLogical.inverse();
    const Matrix viewPrev    = prevViewProj.transpose() * invProj;
    const Matrix clipToPrev  = invProj * invView * viewPrev * projLogical;

    copyMatrixRows(projLogical, constants.cameraViewToClip);
    copyMatrixRows(invProj, constants.clipToCameraView);
    copyMatrixRows(clipToPrev, constants.clipToPrevClip);
    copyMatrixRows(clipToPrev.inverse(), constants.prevClipToClip);

    constants.cameraPinholeOffset = sl::float2{0.0f, 0.0f};

    // Inverse-view rows are the world-space camera axes; row2 points backwards for LH look-at.
    const XMVECTOR right = invView.row0();
    const XMVECTOR up    = invView.row1();
    const XMVECTOR back  = invView.row2();
    const XMVECTOR pos   = invView.row3();
    constants.cameraRight = sl::float3{XMVectorGetX(right), XMVectorGetY(right), XMVectorGetZ(right)};
    constants.cameraUp    = sl::float3{XMVectorGetX(up), XMVectorGetY(up), XMVectorGetZ(up)};
    constants.cameraFwd   = sl::float3{-XMVectorGetX(back), -XMVectorGetY(back), -XMVectorGetZ(back)};
    constants.cameraPos   = sl::float3{XMVectorGetX(pos), XMVectorGetY(pos), XMVectorGetZ(pos)};

    // LH perspective layout (XMMatrixPerspectiveFovLH): derive the projection parameters.
    XMFLOAT4X4 projElems;
    XMStoreFloat4x4(&projElems, projLogical.toSIMD());
    const float proj00 = projElems._11;
    const float proj11 = projElems._22;
    const float proj22 = projElems._33;
    const float proj32 = projElems._43;
    if (proj00 != 0.0f && proj11 != 0.0f && proj22 > 1.0f && proj32 < 0.0f)
    {
      const float depthFactor = -proj32 / proj22;
      constants.cameraNear        = depthFactor / proj22;
      constants.cameraFar         = depthFactor / (proj22 - 1.0f);
      constants.cameraFOV         = 2.0f * std::atan(1.0f / proj11);
      constants.cameraAspectRatio = proj11 / proj00;
    }
  }
}

namespace gfx
{
  CDlssManager::CDlssManager()
  {
    // The ray reconstruction plugin denoises the ray traced lighting; the plain upscale stays loaded
    // next to it, because the switch between the two is a runtime one and the upscale is what a frame
    // without the denoise runs on.
    constexpr sl::Feature c_dlssFeatures[] = {sl::kFeatureDLSS, sl::kFeatureDLSS_RR};

    sl::Preferences preferences;
    preferences.logMessageCallback = &onSlLogMessage;
    preferences.featuresToLoad     = c_dlssFeatures;
    preferences.numFeaturesToLoad  = static_cast<uint32>(std::size(c_dlssFeatures));
    preferences.flags              = sl::PreferenceFlags::eDisableCLStateTracking;
    preferences.engineVersion      = c_engineVersion;
    preferences.projectId          = c_dlssProjectId;

    const auto initResult = slInit(preferences);
    m_initialized = initResult == sl::Result::eOk;
    if (m_initialized)
      logInfo("Streamline initialized");
    else
      logError("Streamline slInit failed, result=", resultToString(initResult));
  }

  void CDlssManager::shutdown() noexcept
  {
    if (!m_initialized)
      return;

    slShutdown();
    m_initialized = false;
    logInfo("Streamline shut down");
  }

  void CDlssManager::setDevice(void* pD3D12Device) noexcept
  {
    if (!m_initialized)
      return;

    const auto setDeviceResult = slSetD3DDevice(pD3D12Device);
    if (setDeviceResult != sl::Result::eOk)
    {
      logError("Streamline slSetD3DDevice failed, result=", resultToString(setDeviceResult));
      return;
    }

    LUID adapterLuid{};
    if (auto pDevice = static_cast<ID3D12Device*>(pD3D12Device))
      adapterLuid = pDevice->GetAdapterLuid();

    sl::AdapterInfo adapterInfo;
    adapterInfo.deviceLUID            = reinterpret_cast<uint8*>(&adapterLuid);
    adapterInfo.deviceLUIDSizeInBytes = sizeof(adapterLuid);

    const auto supportResult = slIsFeatureSupported(sl::kFeatureDLSS, adapterInfo);
    m_featureSupported       = supportResult == sl::Result::eOk;
    if (m_featureSupported)
      logInfo("Streamline: DLSS is supported on the current adapter");
    else
      logWarning("Streamline: DLSS is not supported, result=", resultToString(supportResult));

    // The denoise step is a separate feature of the same plugin family and can be missing on its own
    // (an adapter without ray tracing support, or a driver that ships the upscale alone).
    const auto rayReconstructionResult = slIsFeatureSupported(sl::kFeatureDLSS_RR, adapterInfo);
    m_rayReconstructionSupported       = rayReconstructionResult == sl::Result::eOk;
    if (m_rayReconstructionSupported)
      logInfo("Streamline: DLSS ray reconstruction is supported on the current adapter");
    else
      logWarning("Streamline: DLSS ray reconstruction is not supported, result=", resultToString(rayReconstructionResult));
  }

  void CDlssManager::setMode(EDlssMode mode, uint32 outputWidth, uint32 outputHeight) noexcept
  {
    // setMode is invoked every frame; only reconfigure Streamline when the mode, the output size or
    // the denoise switch actually changed. Reconfiguring resets DLSS temporal history and
    // recreates the NGX feature, which corrupts the output if done per frame.
    if (mode == m_mode && outputWidth == m_outputWidth && outputHeight == m_outputHeight &&
        m_rayReconstructionRequested == m_rayReconstructionConfigured)
      return;

    const auto prevMode         = m_mode;
    const auto prevOutputWidth  = m_outputWidth;
    const auto prevOutputHeight = m_outputHeight;
    const auto prevRenderWidth  = m_renderWidth;
    const auto prevRenderHeight = m_renderHeight;
    const auto prevNeedsReset   = m_needsReset;
    const auto prevRayReconstructionConfigured = m_rayReconstructionConfigured;
    const auto prevRayReconstructionActive     = m_rayReconstructionActive;

    m_mode           = mode;
    m_outputWidth    = outputWidth;
    m_outputHeight   = outputHeight;
    m_renderWidth    = outputWidth;
    m_renderHeight   = outputHeight;
    m_needsReset     = true;

    if (!m_featureSupported || mode == EDlssMode::Off)
    {
      m_rayReconstructionConfigured = m_rayReconstructionRequested;
      m_rayReconstructionActive     = false;
      logInfo("Streamline: DLSS mode set to ", modeName());
      return;
    }
    sl::DLSSOptions options;
    options.mode             = toSlMode(mode);
    options.outputWidth      = outputWidth;
    options.outputHeight     = outputHeight;
    options.colorBuffersHDR  = sl::Boolean::eTrue;
    // The engine shades in linear HDR and tonemaps with a fixed exposure: nothing in it adapts to the
    // image, so the upscaler must not assume the colour scale drifts. Told that it does, it rebalances
    // the history toward the current frame, and after a change as large as a lighting path swap that
    // rebalance is an image that settles several times darker than the frame before it.
    options.useAutoExposure  = sl::Boolean::eFalse;
    options.dlaaPreset       = sl::DLSSPreset::ePresetK;
    options.qualityPreset    = sl::DLSSPreset::ePresetK;
    options.balancedPreset   = sl::DLSSPreset::ePresetK;
    options.performancePreset = sl::DLSSPreset::ePresetM;
    options.ultraPerformancePreset = sl::DLSSPreset::ePresetL;
    options.ultraQualityPreset = sl::DLSSPreset::ePresetK;

    sl::DLSSOptimalSettings settings{};
    const auto settingsResult = slDLSSGetOptimalSettings(options, settings);
    if (settingsResult != sl::Result::eOk)
    {
      // The mode is not usable (e.g. rejected by the installed NGX version). Pushing it
      // into SetOptions would poison the DLSS context, so keep the previous state instead.
      logError("Streamline slDLSSGetOptimalSettings failed, result=", resultToString(settingsResult), ", keeping ", modeName());
      m_mode         = prevMode;
      m_outputWidth  = prevOutputWidth;
      m_outputHeight = prevOutputHeight;
      m_renderWidth  = prevRenderWidth;
      m_renderHeight = prevRenderHeight;
      m_needsReset   = prevNeedsReset;
      m_rayReconstructionConfigured = prevRayReconstructionConfigured;
      m_rayReconstructionActive     = prevRayReconstructionActive;
      return;
    }

    m_renderWidth  = settings.optimalRenderWidth;
    m_renderHeight = settings.optimalRenderHeight;

    const auto optionsResult = slDLSSSetOptions(sl::ViewportHandle{0}, options);
    if (optionsResult != sl::Result::eOk)
    {
      logError("Streamline slDLSSSetOptions failed, result=", resultToString(optionsResult));
      m_mode         = prevMode;
      m_outputWidth  = prevOutputWidth;
      m_outputHeight = prevOutputHeight;
      m_renderWidth  = prevRenderWidth;
      m_renderHeight = prevRenderHeight;
      m_needsReset   = prevNeedsReset;
      m_rayReconstructionConfigured = prevRayReconstructionConfigured;
      m_rayReconstructionActive     = prevRayReconstructionActive;
      return;
    }

    // The denoise is an extension of the mode above, applied on top of it: the frame after it lands
    // reconstructs (and denoises) at the same quality mode the plain upscale would use.
    m_rayReconstructionConfigured = m_rayReconstructionRequested;
    m_rayReconstructionActive     = applyRayReconstructionOptions(mode, outputWidth, outputHeight);

    logInfo("Streamline: DLSS mode set to ", modeName(), " render ", m_renderWidth, "x", m_renderHeight);
  }

void CDlssManager::requestHistoryReset() noexcept
{
  // The temporal history holds the colours of frames that are no longer what the current one renders -
  // after a lighting path change, blending them in is blending a different image. The next evaluate
  // drops them instead.
  m_needsReset = true;
}

  bool CDlssManager::applyRayReconstructionOptions(EDlssMode mode, uint32 outputWidth, uint32 outputHeight) noexcept
  {
    if (!m_rayReconstructionConfigured || !m_rayReconstructionSupported)
      return false;

    sl::DLSSDOptions options;
    options.mode             = toSlMode(mode);
    options.outputWidth      = outputWidth;
    options.outputHeight     = outputHeight;
    // The denoise only takes HDR input, unlike the upscale, and the shading normal and the roughness
    // travel in one guide with the roughness in its alpha channel.
    options.colorBuffersHDR       = sl::Boolean::eTrue;
    options.normalRoughnessMode   = sl::DLSSDNormalRoughnessMode::ePacked;

    // The render size comes from the plugin itself, the way the upscale's does: they agree on the
    // mode, and a disagreement would leave the guides at the wrong size.
    sl::DLSSDOptimalSettings settings{};
    const auto settingsResult = slDLSSDGetOptimalSettings(options, settings);
    if (settingsResult == sl::Result::eOk)
    {
      if (settings.optimalRenderWidth != m_renderWidth || settings.optimalRenderHeight != m_renderHeight)
        logWarning("Streamline: ray reconstruction wants ", settings.optimalRenderWidth, "x", settings.optimalRenderHeight,
                   " where the upscale renders ", m_renderWidth, "x", m_renderHeight);
      m_renderWidth  = settings.optimalRenderWidth;
      m_renderHeight = settings.optimalRenderHeight;
    }
    else
    {
      logWarning("Streamline slDLSSDGetOptimalSettings failed, result=", resultToString(settingsResult), ", keeping the upscale size");
    }

    const auto optionsResult = slDLSSDSetOptions(sl::ViewportHandle{0}, options);
    if (optionsResult != sl::Result::eOk)
    {
      // The frame keeps the plain upscale of the ray traced lighting rather than losing the upscale
      // with the denoise.
      logError("Streamline slDLSSDSetOptions failed, result=", resultToString(optionsResult), ", keeping the plain upscale");
      return false;
    }

    logInfo("Streamline: ray reconstruction on, render ", m_renderWidth, "x", m_renderHeight);
    return true;
  }

  void CDlssManager::setRayReconstruction(bool enabled) noexcept
  {
    if (enabled == m_rayReconstructionRequested)
      return;

    m_rayReconstructionRequested = enabled;
    if (enabled && !m_rayReconstructionSupported)
      logWarning("Streamline: ray reconstruction is not supported on this adapter, the frame keeps the plain upscale");

    // The upscale runs on one of two plugins and their temporal histories are not interchangeable:
    // the first frame after the switch starts from scratch.
    m_needsReset = true;

    logInfo("Streamline: ray reconstruction ", enabled ? "requested" : "not requested");
    setMode(m_mode, m_outputWidth, m_outputHeight);
  }

  const char* CDlssManager::modeName() const noexcept
  {
    switch (m_mode)
    {
    case EDlssMode::Off: return "Off";
    case EDlssMode::DLAA: return "DLAA";
    case EDlssMode::UltraQuality: return "DLSS Ultra Quality";
    case EDlssMode::Quality: return "DLSS Quality";
    case EDlssMode::Balanced: return "DLSS Balanced";
    case EDlssMode::MaxPerformance: return "DLSS Performance";
    case EDlssMode::UltraPerformance: return "DLSS Ultra Performance";
    default: return "?";
    }
  }

  Vec2 CDlssManager::nextJitterOffset() noexcept
  {
    // Halton 2,3 sequence mapped into [-0.5, 0.5) pixel offsets, matching the jitter applied
    // to the render projection so the sampled image moves by a fraction of a texel per frame.
    const auto jitterX = static_cast<float>(halton(m_frameIndex, 2) - 0.5);
    const auto jitterY = static_cast<float>(halton(m_frameIndex, 3) - 0.5);
    ++m_frameIndex;
    return Vec2{jitterX, jitterY};
  }

  void CDlssManager::evaluate(const DlssUpscaleInputs& inputs) noexcept
  {
    if (!m_featureSupported || m_mode == EDlssMode::Off)
      return;

    // The denoise reads all three reflectance guides, and nothing binds them outside the deferred
    // path: a frame that asks for it without them keeps the plain upscale instead of leaving the
    // plugin to read whatever the tags point at.
    const bool denoise = isRayReconstructionActive();
    if (denoise && (!inputs.pDiffuseAlbedo || !inputs.pSpecularAlbedo || !inputs.pNormalRoughness))
    {
      logError("Streamline: ray reconstruction is on but the guides are not bound, skipping the upscale");
      return;
    }

    sl::ViewportHandle viewport{0};

    sl::FrameToken* pFrameToken = nullptr;
    const auto tokenResult = slGetNewFrameToken(pFrameToken, &m_frameIndex);
    if (tokenResult != sl::Result::eOk)
    {
      logError("Streamline slGetNewFrameToken failed, result=", resultToString(tokenResult));
      return;
    }

    sl::Constants constants;
    fillCameraConstants(constants, inputs.view, inputs.proj, inputs.prevViewProj);
    constants.jitterOffset         = sl::float2{inputs.jitterOffset.x(), inputs.jitterOffset.y()};
    constants.mvecScale            = sl::float2{1.0f / static_cast<float>(inputs.renderWidth), 1.0f / static_cast<float>(inputs.renderHeight)};
    constants.cameraMotionIncluded = sl::Boolean::eTrue;
    constants.depthInverted        = sl::Boolean::eFalse;
    constants.motionVectors3D      = sl::Boolean::eFalse;
    constants.motionVectorsJittered = sl::Boolean::eFalse;
    constants.orthographicProjection = sl::Boolean::eFalse;
    constants.motionVectorsDilated  = sl::Boolean::eFalse;
    constants.reset                 = m_needsReset ? sl::Boolean::eTrue : sl::Boolean::eFalse;
    m_needsReset                    = false;

    const auto constantsResult = slSetConstants(constants, *pFrameToken, viewport);
    if (constantsResult != sl::Result::eOk)
    {
      logError("Streamline slSetConstants failed, result=", resultToString(constantsResult));
      return;
    }

    sl::Resource colorIn{sl::ResourceType::eTex2d, inputs.pColorIn, D3D12_RESOURCE_STATE_RENDER_TARGET};
    sl::Resource depth{sl::ResourceType::eTex2d, inputs.pDepth, D3D12_RESOURCE_STATE_DEPTH_WRITE};
    sl::Resource motionVectors{sl::ResourceType::eTex2d, inputs.pMotionVectors, D3D12_RESOURCE_STATE_RENDER_TARGET};
    sl::Resource colorOut{sl::ResourceType::eTex2d, inputs.pColorOut, D3D12_RESOURCE_STATE_UNORDERED_ACCESS};
    // The guides are render targets of the deferred shading pass, the same state the scene color is
    // in when the upscale reads it: the pass wrote them earlier in this frame.
    sl::Resource diffuseAlbedo{sl::ResourceType::eTex2d, inputs.pDiffuseAlbedo, D3D12_RESOURCE_STATE_RENDER_TARGET};
    sl::Resource specularAlbedo{sl::ResourceType::eTex2d, inputs.pSpecularAlbedo, D3D12_RESOURCE_STATE_RENDER_TARGET};
    sl::Resource normalRoughness{sl::ResourceType::eTex2d, inputs.pNormalRoughness, D3D12_RESOURCE_STATE_RENDER_TARGET};

    sl::Extent renderExtent{0, 0, inputs.renderWidth, inputs.renderHeight};
    sl::Extent outputExtent{0, 0, inputs.outputWidth, inputs.outputHeight};

    sl::ResourceTag tags[] = {
        sl::ResourceTag{&colorIn, sl::kBufferTypeScalingInputColor, sl::ResourceLifecycle::eOnlyValidNow, &renderExtent},
        sl::ResourceTag{&depth, sl::kBufferTypeDepth, sl::ResourceLifecycle::eValidUntilPresent, &renderExtent},
        sl::ResourceTag{&motionVectors, sl::kBufferTypeMotionVectors, sl::ResourceLifecycle::eOnlyValidNow, &renderExtent},
        sl::ResourceTag{&diffuseAlbedo, sl::kBufferTypeAlbedo, sl::ResourceLifecycle::eOnlyValidNow, &renderExtent},
        sl::ResourceTag{&specularAlbedo, sl::kBufferTypeSpecularAlbedo, sl::ResourceLifecycle::eOnlyValidNow, &renderExtent},
        sl::ResourceTag{&normalRoughness, sl::kBufferTypeNormalRoughness, sl::ResourceLifecycle::eOnlyValidNow, &renderExtent},
        sl::ResourceTag{&colorOut, sl::kBufferTypeScalingOutputColor, sl::ResourceLifecycle::eOnlyValidNow, &outputExtent},
    };

    // The plain upscale reads the color, the depth and the motion vectors; the denoise reads the
    // reflectance guides next to them, and only those tags are handed to its plugin.
    const sl::BaseStructure* upscalerInputs[] = {&viewport, &tags[0], &tags[1], &tags[2], &tags[6]};
    const sl::BaseStructure* denoiserInputs[] = {
        &viewport, &tags[0], &tags[1], &tags[2], &tags[3], &tags[4], &tags[5], &tags[6]};

    auto* featureInputs          = denoise ? denoiserInputs : upscalerInputs;
    const auto featureInputCount = static_cast<uint32>(denoise ? std::size(denoiserInputs) : std::size(upscalerInputs));

    const auto evaluateResult = slEvaluateFeature(
        denoise ? sl::kFeatureDLSS_RR : sl::kFeatureDLSS,
        *pFrameToken,
        featureInputs,
        featureInputCount,
        reinterpret_cast<sl::CommandBuffer*>(inputs.pCommandList));
    if (evaluateResult != sl::Result::eOk)
      logError("Streamline slEvaluateFeature failed, result=", resultToString(evaluateResult));
  }
}