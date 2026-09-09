module;
#include <Windows.h>
#include <d3d12.h>
#include <iterator>
#include <sl.h>
module Engine.Graphics.DLSS;

import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;

namespace
{
  constexpr uint32 c_dlssApplicationId = 0;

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
}

namespace gfx
{
  CDlssManager::CDlssManager()
  {
    constexpr sl::Feature c_dlssFeatures[] = {sl::kFeatureDLSS};

    sl::Preferences preferences;
    preferences.logMessageCallback = &onSlLogMessage;
    preferences.applicationId      = c_dlssApplicationId;
    preferences.featuresToLoad     = c_dlssFeatures;
    preferences.numFeaturesToLoad  = static_cast<uint32>(std::size(c_dlssFeatures));
    preferences.flags              = sl::PreferenceFlags::eDisableCLStateTracking;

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
}
