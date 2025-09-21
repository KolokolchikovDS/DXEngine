export module Editor.App:FpsCounter;
import Engine.Foundation.Timer;
import <memory>;


namespace app
{
  export class CFpsCounter
  {
  public:
    CFpsCounter()
    {
      m_timer = std::make_unique<timer::CTimer>();
    }

    double getDeltaTime() const noexcept { return m_timer->getDeltaTime(); }
    void start() const noexcept { m_timer->start(); }
    void stop() const noexcept { m_timer->stop(); }
    bool isStopped() const noexcept { return m_timer->isStopped(); }


    double calculateFps()
    {
      m_timer->tick();
      ++m_frameCount;

      if ((m_timer->getTotalTime() - m_timeElapsed) >= 1.0)
      {
        m_fps        = static_cast<double>(m_frameCount);
        m_frameCount = 0;
        m_timeElapsed += 1.0;
        return m_fps;
      }
      return m_fps;
    }

  private:
    std::unique_ptr<timer::CTimer> m_timer = nullptr;
    double m_timeElapsed                   = 0.0;
    int m_frameCount                       = 0;
    double m_fps                           = 0.0;
  };
}