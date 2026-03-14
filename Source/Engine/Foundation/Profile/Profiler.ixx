module;
#define USE_PIX
#include <pix3.h>

#include "Core/AttributeMacros.h"

export module Engine.Foundation.Profiler;
import Engine.Foundation.Color;
import <string>;

constexpr bool c_profilingEnabled = true;

namespace core
{
  struct ProfileCpu
  {
    INLINE_CONSTEXPR ProfileCpu(const char* name, CColor color)
    {
      if constexpr (c_profilingEnabled)
        PIXBeginEvent(PIX_COLOR(color.m_red, color.m_green, color.m_blue), name);
    }

    INLINE_CONSTEXPR ~ProfileCpu()
    {
      if constexpr (c_profilingEnabled)
        PIXEndEvent();
    }

    ProfileCpu(const ProfileCpu&)            = delete;
    ProfileCpu& operator=(const ProfileCpu&) = delete;
  };
}