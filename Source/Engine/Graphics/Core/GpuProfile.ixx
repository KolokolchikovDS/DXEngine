module;
#include <Windows.h>
#define USE_PIX
#include <pix3.h>
#include <d3d12.h>

export module Engine.Graphics.Core.GpuProfiler;
import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Color;

namespace gfx
{
  export struct ProfileGpuCmdList
  {
    __forceinline ProfileGpuCmdList(ID3D12GraphicsCommandList* cmdList, const char* name, core::CColor color)
      : m_cmdList{cmdList}
    {
      if constexpr (c_profilingEnabled)
        PIXBeginEvent(cmdList, PIX_COLOR(color.m_red, color.m_green, color.m_blue), name);
    }

    __forceinline ~ProfileGpuCmdList()
    {
      if constexpr (c_profilingEnabled)
        PIXEndEvent(m_cmdList);
    }

    ProfileGpuCmdList(const ProfileGpuCmdList&)            = delete;
    ProfileGpuCmdList& operator=(const ProfileGpuCmdList&) = delete;

  private:
    ID3D12GraphicsCommandList* m_cmdList;
  };

  export struct ProfileGpuCmdQueue
  {
    __forceinline ProfileGpuCmdQueue(ID3D12CommandQueue* cmdQueue, const char* name, core::CColor color)
      : m_cmdQueue{cmdQueue}
    {
      if constexpr (c_profilingEnabled)
        PIXBeginEvent(cmdQueue, PIX_COLOR(color.m_red, color.m_green, color.m_blue), name);
    }

    __forceinline ~ProfileGpuCmdQueue()
    {
      if constexpr (c_profilingEnabled)
        PIXEndEvent(m_cmdQueue);
    }

    ProfileGpuCmdQueue(const ProfileGpuCmdQueue&)            = delete;
    ProfileGpuCmdQueue& operator=(const ProfileGpuCmdQueue&) = delete;

  private:
    ID3D12CommandQueue* m_cmdQueue;
  };
}