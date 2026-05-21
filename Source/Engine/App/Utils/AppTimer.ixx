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

    void startFrame() noexcept
    {
      m_timer.tick();
      ++m_frameCount;
    }

    void startGpuDrawing() noexcept
    {
      m_gpuTimer.start();
    }

    void stopGpuDrawing() noexcept
    {
      m_gpuTimer.tick();
      m_gpu += m_gpuTimer.getDeltaTime();
      m_gpuTimer.stop();
    }

    std::optional<TimerResult> timerResult()
    {
      const auto timeElapsed = m_timer.getTotalTime() - m_timeElapsed;
      if (timeElapsed >= 1.0)
      {
        m_fps = m_frameCount;
    
        TimerResult res;
        res.fps = m_fps;
        res.dt  = m_timer.getDeltaTime();
        res.mspf = (m_fps > 0) ? (1000.0 / static_cast<double>(m_fps)) : 0.0;
        res.gpuTime = (m_fps > 0) ? ((m_gpu * 1000.0) / static_cast<double>(m_fps)) : 0.0;
        res.cpuTime = res.mspf - res.gpuTime;
        
        m_frameCount = 0;
        m_timeElapsed += timeElapsed;
        m_gpu = 0.0;
    
        return res;
      }
      return std::nullopt;
    }

  private:
    timer::CTimer m_timer;
    timer::CTimer m_gpuTimer;
    double m_timeElapsed = 0.0;
    size_t m_frameCount  = 0;
    size_t m_fps         = 0;
    double m_gpu       = 0.0;
  };
}