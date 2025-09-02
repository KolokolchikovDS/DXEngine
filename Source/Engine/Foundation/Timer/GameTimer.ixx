export module Engine.Foundation.Timer;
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

  private:
    double m_secondsPerCount{};
    double m_deltaTime{};
    std::int64_t m_baseTime{};
    std::int64_t m_pausedTime{};
    std::int64_t m_stopTime{};
    std::int64_t m_prevTime{};
    std::int64_t m_currTime{};
    bool m_isStopped = false;
  };
}