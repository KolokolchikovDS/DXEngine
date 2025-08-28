module;
#include <Windows.h>

export module MLogger:MLogWriter;

namespace logger
{
  export class CLogWriter
  {
  public:
    static void writeLog(const char* str)
    {
      OutputDebugString(str);
      OutputDebugString("\n");
    }
    
  };
}