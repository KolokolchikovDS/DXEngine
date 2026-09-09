module;
#include <Windows.h>
#include <d3d12.h>
#include <DirectXMath.h>
#include <cmath>
#include <iterator>
#include <sl.h>
#include <sl_dlss.h>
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
    constexpr sl::Feature c_dlssFeatures[] = {sl::kFeatureDLSS};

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
  }

  void CDlssManager::setMode(EDlssMode mode, uint32 outputWidth, uint32 outputHeight) noexcept
  {
    // setMode is invoked every frame; only reconfigure Streamline when the mode or the
    // output size actually changed. Reconfiguring resets DLSS temporal history and
    // recreates the NGX feature, which corrupts the output if done per frame.
    if (mode == m_mode && outputWidth == m_outputWidth && outputHeight == m_outputHeight)
      return;

    const auto prevMode         = m_mode;
    const auto prevOutputWidth  = m_outputWidth;
    const auto prevOutputHeight = m_outputHeight;
    const auto prevRenderWidth  = m_renderWidth;
    const auto prevRenderHeight = m_renderHeight;
    const auto prevNeedsReset   = m_needsReset;

    m_mode           = mode;
    m_outputWidth    = outputWidth;
    m_outputHeight   = outputHeight;
    m_renderWidth    = outputWidth;
    m_renderHeight   = outputHeight;
    m_needsReset     = true;

    if (!m_featureSupported || mode == EDlssMode::Off)
    {
      logInfo("Streamline: DLSS mode set to ", modeName());
      return;
    }
    sl::DLSSOptions options;
    options.mode             = toSlMode(mode);
    options.outputWidth      = outputWidth;
    options.outputHeight     = outputHeight;
    options.colorBuffersHDR  = sl::Boolean::eTrue;
    options.useAutoExposure  = sl::Boolean::eTrue;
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
      return;
    }

    logInfo("Streamline: DLSS mode set to ", modeName(), " render ", m_renderWidth, "x", m_renderHeight);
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

  void CDlssManager::evaluate(
      void* pCommandList,
      void* pColorIn,
      void* pDepth,
      void* pMotionVectors,
      void* pColorOut,
      uint32 renderWidth,
      uint32 renderHeight,
      uint32 outputWidth,
      uint32 outputHeight,
      Vec2 jitterOffset,
      const Matrix& view,
      const Matrix& proj,
      const Matrix& prevViewProj) noexcept
  {
    if (!m_featureSupported || m_mode == EDlssMode::Off)
      return;

    sl::ViewportHandle viewport{0};

    sl::FrameToken* pFrameToken = nullptr;
    const auto tokenResult = slGetNewFrameToken(pFrameToken, &m_frameIndex);
    if (tokenResult != sl::Result::eOk)
    {
      logError("Streamline slGetNewFrameToken failed, result=", resultToString(tokenResult));
      return;
    }

    sl::Constants constants;
    fillCameraConstants(constants, view, proj, prevViewProj);
    constants.jitterOffset         = sl::float2{jitterOffset.x(), jitterOffset.y()};
    constants.mvecScale            = sl::float2{1.0f / static_cast<float>(renderWidth), 1.0f / static_cast<float>(renderHeight)};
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

    sl::Resource colorIn{sl::ResourceType::eTex2d, pColorIn, D3D12_RESOURCE_STATE_RENDER_TARGET};
    sl::Resource depth{sl::ResourceType::eTex2d, pDepth, D3D12_RESOURCE_STATE_DEPTH_WRITE};
    sl::Resource motionVectors{sl::ResourceType::eTex2d, pMotionVectors, D3D12_RESOURCE_STATE_RENDER_TARGET};
    sl::Resource colorOut{sl::ResourceType::eTex2d, pColorOut, D3D12_RESOURCE_STATE_UNORDERED_ACCESS};

    sl::Extent renderExtent{0, 0, renderWidth, renderHeight};
    sl::Extent outputExtent{0, 0, outputWidth, outputHeight};

    sl::ResourceTag tags[] = {
        sl::ResourceTag{&colorIn, sl::kBufferTypeScalingInputColor, sl::ResourceLifecycle::eOnlyValidNow, &renderExtent},
        sl::ResourceTag{&depth, sl::kBufferTypeDepth, sl::ResourceLifecycle::eValidUntilPresent, &renderExtent},
        sl::ResourceTag{&motionVectors, sl::kBufferTypeMotionVectors, sl::ResourceLifecycle::eOnlyValidNow, &renderExtent},
        sl::ResourceTag{&colorOut, sl::kBufferTypeScalingOutputColor, sl::ResourceLifecycle::eOnlyValidNow, &outputExtent},
    };

    const sl::BaseStructure* inputs[] = {
        &viewport,
        &tags[0],
        &tags[1],
        &tags[2],
        &tags[3],
    };

    const auto evaluateResult = slEvaluateFeature(
        sl::kFeatureDLSS,
        *pFrameToken,
        inputs,
        static_cast<uint32>(std::size(inputs)),
        reinterpret_cast<sl::CommandBuffer*>(pCommandList));
    if (evaluateResult != sl::Result::eOk)
      logError("Streamline slEvaluateFeature failed, result=", resultToString(evaluateResult));
  }
}