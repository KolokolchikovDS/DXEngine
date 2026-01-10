export module Engine.App:FpsCounter;
import Engine.Foundation.Timer;
import Engine.Foundation.CoreTypes;
import <memory>;
import <optional>;


namespace app
{
  export class CFpsCounter
  {
  public:
    CFpsCounter()
    {
      m_timer = makeUniquePtr<timer::CTimer>();
    }

    double getDeltaTime() const noexcept { return m_timer->getDeltaTime(); }
    void start() noexcept { m_timer->start(); }
    void stop() noexcept { m_timer->stop(); }
    bool isStopped() const noexcept { return m_timer->isStopped(); }

    void tick() noexcept
    {
      m_timer->tick();
      ++m_frameCount;
    }
    
    std::optional<int32> calculateFps()
    {
      if ((m_timer->getTotalTime() - m_timeElapsed) >= 1.0)
      {
        m_fps        = m_frameCount;
        m_frameCount = 0;
        m_timeElapsed += 1.0;
        return m_fps;
      }
      return std::nullopt;
    }

  private:
    std::unique_ptr<timer::CTimer> m_timer = nullptr;
    double m_timeElapsed                   = 0.0;
    int32 m_frameCount                     = 0;
    int32 m_fps                           = 0;
  };
}