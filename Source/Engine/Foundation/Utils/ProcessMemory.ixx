module;
#include <Windows.h>
#include <psapi.h>
export module Engine.Foundation.ProcessMemory;

import Engine.Foundation.CoreTypes;


namespace core
{
  export struct ProcessMemoryInfo
  {
    uint64 workingSetBytes = 0;
    uint64 privateBytes    = 0;
  };

  export ProcessMemoryInfo getProcessMemoryInfo()
  {
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc)))
      return {pmc.WorkingSetSize, pmc.PrivateUsage};
    return {};
  }
}