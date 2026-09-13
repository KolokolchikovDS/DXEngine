module;
#include <chrono>

export module Engine.Foundation.ScopedTimer;

import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;


namespace core
{
  export class CScopedTimer
  {
  public:
    explicit CScopedTimer(FStringView name)
      : m_name{name},
        m_start{Clock::now()}
    {
    }

    ~CScopedTimer() { logInfo("[TIMER] ", m_name, ": ", elapsedMs(), " ms"); }

    CScopedTimer(const CScopedTimer&)            = delete;
    CScopedTimer& operator=(const CScopedTimer&) = delete;

    double elapsedMs() const noexcept { return std::chrono::duration<double, std::milli>(Clock::now() - m_start).count(); }

  private:
    using Clock = std::chrono::steady_clock;

    FStringView m_name;
    Clock::time_point m_start;
  };
}
