module;
#include <Windows.h>
#define USE_PIX
#pragma warning(push, 0)
#include <pix3.h>
#pragma warning(pop)

export module Engine.Foundation.CpuProfiler;
import Engine.Foundation.Color;

export
{
  // TODO: move to config
  constexpr auto c_profilingEnabled = true;
  
  constexpr auto c_sceneColor = core::CColor::blue();
  constexpr auto c_appColor = core::CColor::cyan();
  constexpr auto c_gfxColor = core::CColor::red();
  constexpr auto c_inputColor = core::CColor::magenta();
}

namespace core
{
  export struct ProfileCpu
  {
     ProfileCpu(const char* name, CColor color)
    {
      if constexpr (c_profilingEnabled)
        PIXBeginEvent(PIX_COLOR(color.m_red, color.m_green, color.m_blue), name);
    }

    ~ProfileCpu()
    {
      if constexpr (c_profilingEnabled)
        PIXEndEvent();
    }

    ProfileCpu(const ProfileCpu&)            = delete;
    ProfileCpu& operator=(const ProfileCpu&) = delete;
  };

  
}