module;
#include <utility>
export module Engine.Foundation.Logger;
import Engine.Foundation.StringFormatter;
import Engine.Foundation.LogWriter;
import Engine.Foundation.LogManager;


namespace logger
{
#if defined(ENGINE_CONFIG_DEBUG) || defined(ENGINE_CONFIG_RELWITHDEBINFO)
  inline constexpr bool c_isLoggingEnabled = true;
#else
  inline constexpr bool c_isLoggingEnabled = false;
#endif
  CLogManager g_logManager;
}

export template <typename... Ts>
void logInfo(Ts&&... args)
{
  if constexpr (logger::c_isLoggingEnabled)
    logger::g_logManager.log("[INFO] ", std::forward<Ts>(args)...);
}

export template <typename... Ts>
void logWarning(Ts&&... args)
{
  if constexpr (logger::c_isLoggingEnabled)
    logger::g_logManager.log("[WARNING] ", std::forward<Ts>(args)...);
}

export template <typename... Ts>
void logError(Ts&&... args)
{
  if constexpr (logger::c_isLoggingEnabled)
    logger::g_logManager.log("[ERROR] ", std::forward<Ts>(args)...);
}

export template <typename... Ts>
void logFatal(Ts&&... args)
{
  if constexpr (logger::c_isLoggingEnabled)
    logger::g_logManager.log("[FATAL] ", std::forward<Ts>(args)...);
}

export logger::CStringFormatter& getStringFormatter()
{
  return logger::g_logManager.getFormatter();
}