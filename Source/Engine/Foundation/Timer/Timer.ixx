export module Engine.Foundation.Timer;
import Engine.Foundation.CoreTypes;


namespace timer
{
  export class CTimer
  {
  public:
    CTimer();
    double getDeltaTime() const noexcept { return m_deltaTime; }
    double getTotalTime() const noexcept;
    double now() const noexcept;
    void reset() noexcept;
    void start() noexcept;
    void stop() noexcept;
    void tick() noexcept;
    bool isStopped() const noexcept { return m_isStopped; }

  private:
    double m_secondsPerCount{};
    double m_deltaTime{};
    int64 m_baseTime{};
    int64 m_pausedTime{};
    int64 m_stopTime{};
    int64 m_prevTime{};
    int64 m_currTime{};
    bool m_isStopped = false;
  };
}