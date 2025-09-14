export module Engine.Foundation.Logger;
import :StringFormatter;
import :LogWriter;
import :LogManager;


inline constexpr bool g_isLoggingEnabled = true;
logger::CLogManager g_logManager;


export template <typename... Ts>
void logInfo(Ts&&... args)
{
  if constexpr (g_isLoggingEnabled)
    g_logManager.log("[INFO] ", std::forward<Ts>(args)...);
}

export template <typename... Ts>
void logWarning(Ts&&... args)
{
  if constexpr (g_isLoggingEnabled)
    g_logManager.log("[WARNING] ", std::forward<Ts>(args)...);
}

export template <typename... Ts>
void logError(Ts&&... args)
{
  if constexpr (g_isLoggingEnabled)
    g_logManager.log("[ERROR] ", std::forward<Ts>(args)...);
}

export template <typename... Ts>
void logFatal(Ts&&... args)
{
  if constexpr (g_isLoggingEnabled)
    g_logManager.log("[FATAL] ", std::forward<Ts>(args)...);
}

export logger::CStringFormatter& getStringFormatter()
{
  return g_logManager.getFormatter();
}