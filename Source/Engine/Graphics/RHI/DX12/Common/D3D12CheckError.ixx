module;
#include <comdef.h>
export module Engine.Graphics.RHI.DX12.CheckError;
import Engine.Foundation.CoreTypes;
import <source_location>;

namespace dx12
{
  struct SCheckerToken
  {
  };

  export inline constexpr SCheckerToken Check;

  struct SHrGrabber
  {
    SHrGrabber(HRESULT hr, const std::source_location& loc = std::source_location::current()) noexcept;
    HRESULT m_hr;
    std::source_location m_location;
  };

  export void operator>>(SHrGrabber grabber, SCheckerToken);
}