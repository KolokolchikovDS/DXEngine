#include <gtest/gtest.h>

import <thread>;
import Engine.Foundation.Timer;
import Engine.Foundation.CoreTypes;


namespace timerTest
{
  struct FGameTimerTest : public ::testing::Test
  {
    timer::CGameTimer m_timer;
    volatile float m_dummy{};
  };

  TEST_F(FGameTimerTest, initialization)
  {
    // Given
    m_timer.reset();

    // Then
    EXPECT_NEAR(m_timer.getDeltaTime(), 0.0f, 0.000001f);
    EXPECT_NEAR(m_timer.getTotalTime(), 0.0f, 0.000001f);
  }

  TEST_F(FGameTimerTest, basicTimeProgression)
  {
    // Given
    m_timer.reset();
    m_timer.tick();

    // When
    for (int32 i = 0; i < 1000000; ++i)
      m_dummy++;
    m_timer.tick();

    // Then
    auto dt = m_timer.getDeltaTime();
    auto tt = m_timer.getTotalTime();
    EXPECT_NEAR(dt, 0.002f, 0.0005f);
    EXPECT_NEAR(tt, 0.002f, 0.0005f);
  }

  TEST_F(FGameTimerTest, resetTimer)
  {
    // Given
    m_timer.reset();
    m_timer.tick();

    // When
    for (int32 i = 0; i < 1000000; ++i)
      m_dummy++;
    m_timer.tick();
    m_timer.reset();

    // Then
    EXPECT_NEAR(m_timer.getDeltaTime(), 0.0f, 0.000001f);
    EXPECT_NEAR(m_timer.getTotalTime(), 0.0f, 0.000001f);
  }

  TEST_F(FGameTimerTest, stopTimer)
  {
    // Given
    m_timer.reset();
    m_timer.start();
    m_timer.tick();

    // When
    for (int32 i = 0; i < 1000000; ++i)
      m_dummy++;
    m_timer.tick();
    m_timer.stop();

    // Simulate some work after stopping the timer
    for (int32 i = 0; i < 1000000; ++i)
      m_dummy++;
    m_timer.tick();

    // Then
    auto dt = m_timer.getDeltaTime();
    auto tt = m_timer.getTotalTime();
    EXPECT_NEAR(dt, 0.0f, 0.000001f); // Delta time should be 0 after stopping
    EXPECT_NEAR(tt, 0.002f, 0.001f); // Total time should remain unchanged
  }

  TEST_F(FGameTimerTest, restartAfterStop)
  {
    // Given
    m_timer.reset();
    m_timer.start();

    // When
    for (int32 i = 0; i < 1000000; ++i)
      m_dummy++;
    m_timer.tick();
    m_timer.stop();
    m_timer.start();

    // Simulate some work after stopping the timer
    for (int32 i = 0; i < 1000000; ++i)
      m_dummy++;

    m_timer.tick();

    // Then
    auto dt = m_timer.getDeltaTime();
    auto tt = m_timer.getTotalTime();
    EXPECT_NEAR(dt, 0.002f, 0.001f); // Delta time should reflect the new tick
    EXPECT_NEAR(tt, 0.004f, 0.001f); // Total time should include previous and new ticks
  }
}