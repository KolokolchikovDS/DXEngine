module;
#include <Windows.h>
#include <iostream>
export module Engine.Foundation.LogWriter;


namespace logger
{
  inline constexpr bool g_isLogWritingToOutput  = true;
  inline constexpr bool g_isLogWritingToConsole = true;
  inline constexpr bool g_isLogWritingToFile    = false;

  export class CLogWriter
  {
  public:
    static void writeLog(const char* str)
    {
      if constexpr (g_isLogWritingToOutput)
        writeOnOutput(str);
      if constexpr (g_isLogWritingToConsole)
        writeOnConsole(str);
      if constexpr (g_isLogWritingToFile)
        writeOnFile(str);
    }

  private:
    static void writeOnOutput(const char* str)
    {
      OutputDebugString(str);
      OutputDebugString("\n");
    }

    static void writeOnConsole(const char* str) { std::cout << str << "\n"; }

    static void writeOnFile(const char*)
    {
      //TODO: writeOnFileImplementation
    }
  };
}