module;
#include <comdef.h>

module Engine.Graphics.RHI.DX12.CheckError;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <format>;
import <string>;
import <source_location>;
import <stdexcept>;

dx12::SHrGrabber::SHrGrabber(HRESULT hr, const std::source_location& loc) noexcept
  : m_hr(hr),
    m_location(loc)
{
}

void dx12::operator>>(SHrGrabber grabber, SCheckerToken)
{
  if (FAILED(grabber.m_hr))
  {
    _com_error error(grabber.m_hr);
    auto message = std::format("Graphics error: {}\n \n {}({})", error.ErrorMessage(), grabber.m_location.file_name(), grabber.m_location.line());
    logError(message);
    assert(false);
  }
}