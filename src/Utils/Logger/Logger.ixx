export module MLogger;
export import :MStringFormatter;
import :MLogWriter;


import <string>;

namespace logger
{
  inline constexpr bool g_isLoggingEnabled = true;
}

namespace logger
{
  class CLogManager
  {
  public:
    template <typename... Ts>
    static void log(Ts&& ... args)
    {
      m_formatter.createLog(std::forward<Ts>(args)...);
      m_writer.writeLog(m_formatter.getLog());
    }

  private:
    static inline thread_local CStringFormatter m_formatter{};
    static inline thread_local CLogWriter m_writer;
  };
}

namespace logger
{
  CLogManager g_logManager{};
}

export template <typename... Ts>
 void logInfo(Ts&& ... args)
{
  if constexpr (logger::g_isLoggingEnabled)
    logger::g_logManager.log("[INFO] ", std::forward<Ts>(args)...);
}

export template <typename... Ts>
void logWarning(Ts&& ... args)
{
  if constexpr (logger::g_isLoggingEnabled)
    logger::g_logManager.log("[WARNING] ", std::forward<Ts>(args)...);
}

export template <typename... Ts>
void logError(Ts&& ... args)
{
  if constexpr (logger::g_isLoggingEnabled)
    logger::g_logManager.log("[ERROR] ", std::forward<Ts>(args)...);
}