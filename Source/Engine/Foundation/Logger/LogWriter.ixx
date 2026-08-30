module;
#include <Windows.h>
#include <iostream>
export module Engine.Foundation.LogWriter;


namespace logger
{
  inline constexpr bool c_isLogWritingToOutput  = true;
  inline constexpr bool c_isLogWritingToConsole = true;
  inline constexpr bool c_isLogWritingToFile    = false;

  export class CLogWriter
  {
  public:
    static void writeLog(const char* str)
    {
      if constexpr (c_isLogWritingToOutput)
        writeOnOutput(str);
      if constexpr (c_isLogWritingToConsole)
        writeOnConsole(str);
      if constexpr (c_isLogWritingToFile)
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