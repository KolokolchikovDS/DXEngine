module;
#include "Windows.h"
module Engine.Foundation.Timer;


timer::CGameTimer::CGameTimer()
{
  std::int64_t countsPerSec;
  QueryPerformanceFrequency((LARGE_INTEGER*)&countsPerSec);
  m_secondsPerCount = 1.0 / static_cast<double>(countsPerSec);
}

float timer::CGameTimer::getTotalTime() const noexcept
{
  if (m_isStopped)
    return static_cast<float>(((m_stopTime - m_pausedTime) - m_baseTime) * m_secondsPerCount);
  else
    return static_cast<float>(((m_currTime - m_pausedTime) - m_baseTime) * m_secondsPerCount);
}

void timer::CGameTimer::reset() noexcept
{
  std::int64_t currTime;
  QueryPerformanceCounter((LARGE_INTEGER*)&currTime);
  m_currTime  = currTime;
  m_baseTime  = currTime;
  m_prevTime  = currTime;
  m_stopTime  = 0;
  m_isStopped = false;
  m_deltaTime = 0.0;
}

void timer::CGameTimer::start() noexcept
{
  std::int64_t startTime;
  QueryPerformanceCounter((LARGE_INTEGER*)&startTime);
  if (m_isStopped)
  {
    m_pausedTime += (startTime - m_stopTime);
    m_prevTime  = startTime;
    m_stopTime  = 0;
    m_isStopped = false;
  }
}

void timer::CGameTimer::stop() noexcept
{
  if (!m_isStopped)
  {
    std::int64_t currTime;
    QueryPerformanceCounter((LARGE_INTEGER*)&currTime);
    m_stopTime  = currTime;
    m_isStopped = true;
    m_deltaTime = 0.0;
  }
}

void timer::CGameTimer::tick() noexcept
{
  if (m_isStopped)
  {
    m_deltaTime = 0.0;
    return;
  }
  std::int64_t currTime;
  QueryPerformanceCounter((LARGE_INTEGER*)&currTime);
  m_currTime  = currTime;
  m_deltaTime = (m_currTime - m_prevTime) * m_secondsPerCount;
  m_prevTime  = m_currTime;

  if (m_deltaTime < 0.0)
    m_deltaTime = 0.0;
}