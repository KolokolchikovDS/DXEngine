module;
#include <Windows.h>

export module Logger:LogWriter;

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