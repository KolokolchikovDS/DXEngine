export module Engine.Foundation.Timer;
import Engine.Foundation.CoreTypes;
import <cstdint>;


namespace timer
{
  export class CGameTimer
  {
  public:
    CGameTimer();
    constexpr float getDeltaTime() const noexcept { return static_cast<float>(m_deltaTime); }
    float getTotalTime() const noexcept;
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