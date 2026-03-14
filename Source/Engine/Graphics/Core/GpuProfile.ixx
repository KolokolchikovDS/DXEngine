module;
#include <Windows.h>
#include <d3d12.h>
#include <nvrhi/nvrhi.h>
#define USE_PIX
#include <pix3.h>

export module Engine.Graphics.Core.GpuProfiler;
import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Color;

namespace gfx
{
  export constexpr auto c_gpuColor = core::CColor::orange();;

  export struct ProfileGpuCmdList
  {
    ProfileGpuCmdList(nvrhi::CommandListHandle cmdList, const char* name, core::CColor color)
      : m_nativeCmdList{(ID3D12GraphicsCommandList*)cmdList->getNativeObject(nvrhi::ObjectTypes::D3D12_GraphicsCommandList)}
    {
      if constexpr (c_profilingEnabled)
        PIXBeginEvent(m_nativeCmdList, PIX_COLOR(color.m_red, color.m_green, color.m_blue), name);
    }

    ~ProfileGpuCmdList()
    {
      if constexpr (c_profilingEnabled)
        PIXEndEvent(m_nativeCmdList);
    }

    ProfileGpuCmdList(const ProfileGpuCmdList&)            = delete;
    ProfileGpuCmdList& operator=(const ProfileGpuCmdList&) = delete;

  private:
    ID3D12GraphicsCommandList* m_nativeCmdList;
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