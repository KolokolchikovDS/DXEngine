#include <gtest/gtest.h>

import <thread>;
import MTimer;


namespace timerTest
{
  struct gameTimerTest : public ::testing::Test
  {
    timer::CGameTimer m_timer;
  };

  TEST_F(gameTimerTest, initialization)
  {
    m_timer.reset();
    EXPECT_NEAR(m_timer.getDeltaTime(), 0.0f, 0.00001f);
    EXPECT_NEAR(m_timer.getTotalTime(), 0.0f, 0.00001f);
  }

  TEST_F(gameTimerTest, basicTimeProgression)
  {
    m_timer.reset();
    m_timer.tick();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    m_timer.tick();

    EXPECT_NEAR(m_timer.getDeltaTime(), 0.1f, 0.015f);
    EXPECT_NEAR(m_timer.getTotalTime(), 0.1f, 0.015f);
  }
  
  TEST_F(gameTimerTest, pauseAndResume)
  {
    m_timer.reset();
    m_timer.tick();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    m_timer.tick();

    float initialTime = m_timer.getTotalTime();

    m_timer.stop();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_NEAR(m_timer.getTotalTime(), initialTime, 0.001f);

    m_timer.start();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    m_timer.tick();

    EXPECT_NEAR(m_timer.getTotalTime(), initialTime + 0.1f, 0.01f);
  }
  
  TEST_F(gameTimerTest, reset)
  {
    m_timer.reset();
    m_timer.tick();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    m_timer.tick();
    m_timer.reset();

    EXPECT_NEAR(m_timer.getTotalTime(), 0.0f, 0.001f);
    EXPECT_NEAR(m_timer.getDeltaTime(), 0.0f, 0.001f);
  }

  TEST_F(gameTimerTest, sequentialTicks)
  {
    m_timer.reset();
    m_timer.tick();

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    m_timer.tick();
    float firstDelta = m_timer.getDeltaTime();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    m_timer.tick();
    float secondDelta = m_timer.getDeltaTime();

    EXPECT_GT(secondDelta, firstDelta);
    EXPECT_GT(secondDelta, 0.0f);
    EXPECT_LT(secondDelta, 0.2f);
  }

  TEST_F(gameTimerTest, stopAccuracy)
  {
    m_timer.reset();
    m_timer.tick();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    m_timer.tick();
    float timeBeforeStop = m_timer.getTotalTime();
    m_timer.stop();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_NEAR(m_timer.getTotalTime(), timeBeforeStop, 0.001f);
    EXPECT_NEAR(m_timer.getDeltaTime(), 0.0f, 0.001f);
  }
  
  TEST_F(gameTimerTest, multipleStartStop)
  {
    m_timer.reset();
    m_timer.tick();

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    m_timer.tick();
    m_timer.stop();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    m_timer.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    m_timer.tick();

    EXPECT_NEAR(m_timer.getTotalTime(), 0.10f, 0.03f);
  }

  TEST_F(gameTimerTest, maxDeltaTimeLimit)
  {
    m_timer.reset();

    auto startTime = std::chrono::steady_clock::now();
    while (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - startTime).count() <
      1000)
      m_timer.tick();

    EXPECT_LE(m_timer.getDeltaTime(), 0.25f);
  }

  TEST_F(gameTimerTest, highFrequencyFrames)
  {
    m_timer.reset();

    for (int i = 0; i < 100; ++i)
    {
      m_timer.tick();
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    EXPECT_GT(m_timer.getDeltaTime(), 0.0f);
    EXPECT_LT(m_timer.getDeltaTime(), 0.1f);
  }

  TEST_F(gameTimerTest, longRunningAccuracy)
  {
    m_timer.reset();

    auto start = std::chrono::steady_clock::now();

    while (std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - start).count() < 5)
    {
      m_timer.tick();
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    EXPECT_NEAR(m_timer.getTotalTime(), 5.0f, 0.5f);
  }

  TEST_F(gameTimerTest, consecutiveStops)
  {
    m_timer.reset();
    m_timer.tick();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    m_timer.tick();

    m_timer.stop();
    float firstStopTime = m_timer.getTotalTime();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    m_timer.stop();
    float secondStopTime = m_timer.getTotalTime();

    EXPECT_NEAR(firstStopTime, secondStopTime, 0.001f);
  }

  TEST_F(gameTimerTest, longPauseResume)
  {
    m_timer.reset();
    m_timer.tick();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    m_timer.tick();
    m_timer.stop();
    std::this_thread::sleep_for(std::chrono::seconds(2));
    m_timer.start();
    m_timer.tick();

    EXPECT_NEAR(m_timer.getTotalTime(), 0.1f, 0.05f);
  }

  TEST_F(gameTimerTest, performanceTest)
  {
    m_timer.reset();
    auto start = std::chrono::steady_clock::now();

    for (int i = 0; i < 10000; ++i)
      m_timer.tick();

    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    EXPECT_LT(duration.count(), 100); // ������ 100 �� �� 10000 �����
  }
}
