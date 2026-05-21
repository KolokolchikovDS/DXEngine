export module Engine.App:Timer;
import Engine.Foundation.Timer;
import Engine.Foundation.CoreTypes;
import <memory>;
import <optional>;


namespace app
{
  export class CAppTimer
  {
  public:
    double getDeltaTime() const noexcept { return m_timer.getDeltaTime(); }
    void start() noexcept { m_timer.start(); }
    void stop() noexcept { m_timer.stop(); }
    bool isStopped() const noexcept { return m_timer.isStopped(); }

    void tick() noexcept
    {
      m_timer.tick();
      ++m_frameCount;
    }

    std::optional<size_t> calculateFps()
    {
      if ((m_timer.getTotalTime() - m_timeElapsed) >= 1.0)
      {
        m_fps        = m_frameCount;
        m_frameCount = 0;
        m_timeElapsed += 1.0;
        return m_fps;
      }
      return std::nullopt;
    }

  private:
    timer::CTimer m_timer;
    double m_timeElapsed = 0.0;
    size_t m_frameCount   = 0;
    size_t m_fps          = 0;
  };
}