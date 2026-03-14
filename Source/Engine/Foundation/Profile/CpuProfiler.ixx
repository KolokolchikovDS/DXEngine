module;
#include <Windows.h>
#define USE_PIX
#include <pix3.h>

export module Engine.Foundation.CpuProfiler;
import Engine.Foundation.Color;

export
{
  constexpr auto c_profilingEnabled = true;
  
  constexpr auto c_sceneColor = core::CColor::blue();
  constexpr auto c_appColor = core::CColor::cyan();
  constexpr auto c_gfxColor = core::CColor::red();
  constexpr auto c_gpuColor = core::CColor::orange();
  constexpr auto c_inputColor = core::CColor::magenta();
}

namespace core
{
  export struct ProfileCpu
  {
    __forceinline  ProfileCpu(const char* name, CColor color)
    {
      if constexpr (c_profilingEnabled)
        PIXBeginEvent(PIX_COLOR(color.m_red, color.m_green, color.m_blue), name);
    }

    __forceinline  ~ProfileCpu()
    {
      if constexpr (c_profilingEnabled)
        PIXEndEvent();
    }

    ProfileCpu(const ProfileCpu&)            = delete;
    ProfileCpu& operator=(const ProfileCpu&) = delete;
  };

  
}