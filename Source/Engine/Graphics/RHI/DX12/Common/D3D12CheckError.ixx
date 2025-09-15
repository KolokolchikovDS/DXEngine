module;
#include <comdef.h>
export module Engine.Graphics.RHI.DX12.DeviceManager:CheckError;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <format>;
import <string>;
import <source_location>;
import <cassert>;


namespace dx12
{
  struct SCheckerToken
  {
  };

  export inline constexpr SCheckerToken Check;

  struct SHrGrabber
  {
    SHrGrabber(HRESULT hr, const std::source_location& loc = std::source_location::current()) noexcept
      : m_hr(hr),
        m_location(loc)
    {
    }

    HRESULT m_hr;
    std::source_location m_location;
  };

  export void operator>>(SHrGrabber grabber, SCheckerToken)
  {
    if (FAILED(grabber.m_hr))
    {
      _com_error error(grabber.m_hr);
      auto message = std::format("Graphics error: {}\n \n {}({})", error.ErrorMessage(), grabber.m_location.file_name(), grabber.m_location.line());
      logError(message);
      assert(false);
    }
  }
}