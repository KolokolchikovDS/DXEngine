module;
#include "Windows.h"
module Engine.Foundation.Timer;

static int64 qpcNow() noexcept
{
  LARGE_INTEGER li{};
  ::QueryPerformanceCounter(&li);
  return static_cast<int64>(li.QuadPart);
}

timer::CTimer::CTimer()
{
  LARGE_INTEGER freq{};
  if (!::QueryPerformanceFrequency(&freq) || freq.QuadPart <= 0)
    m_secondsPerCount = 0.0;
  else
    m_secondsPerCount = 1.0 / static_cast<double>(freq.QuadPart);
  reset();
}

double timer::CTimer::getTotalTime() const noexcept
{
  if (m_isStopped)
    return static_cast<double>((m_stopTime - m_pausedTime) - m_baseTime) * m_secondsPerCount;
  return static_cast<double>((m_currTime - m_pausedTime) - m_baseTime) * m_secondsPerCount;
}

double timer::CTimer::now() const noexcept
{
  if (m_isStopped)
    return static_cast<double>((m_stopTime - m_pausedTime) - m_baseTime) * m_secondsPerCount;
  return static_cast<double>((qpcNow() - m_pausedTime) - m_baseTime) * m_secondsPerCount;
}

void timer::CTimer::reset() noexcept
{
  const int64 now = qpcNow();
  m_currTime      = now;
  m_baseTime      = now;
  m_prevTime      = now;
  m_stopTime      = 0;
  m_pausedTime    = 0;
  m_isStopped     = false;
  m_deltaTime     = 0.0;
}

void timer::CTimer::start() noexcept
{
  if (!m_isStopped)
    return;

  const int64 startTime = qpcNow();
  m_pausedTime += (startTime - m_stopTime);
  m_prevTime  = startTime;
  m_stopTime  = 0;
  m_isStopped = false;
}

void timer::CTimer::stop() noexcept
{
  if (m_isStopped)
    return;

  m_stopTime  = qpcNow();
  m_isStopped = true;
  m_deltaTime = 0.0;
}

void timer::CTimer::tick() noexcept
{
  if (m_isStopped)
  {
    m_deltaTime = 0.0;
    return;
  }
  const int64 now = qpcNow();
  m_currTime      = now;
  m_deltaTime     = static_cast<double>(m_currTime - m_prevTime) * m_secondsPerCount;
  m_prevTime      = m_currTime;

  if (m_deltaTime < 0.0)
    m_deltaTime = 0.0;

  constexpr double maxDelta = 0.25;
  if (m_deltaTime > maxDelta)
    m_deltaTime = maxDelta;
}