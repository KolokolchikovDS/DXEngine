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
    
    for (int32 i = 0; i < 1000000; ++i)
      m_dummy++;
    m_timer.tick();

    // Then
    auto dt = m_timer.getDeltaTime();
    auto tt = m_timer.getTotalTime();
    EXPECT_NEAR(dt, 0.0f, 0.000001f);
    EXPECT_NEAR(tt, 0.002f, 0.001f); 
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
    
    for (int32 i = 0; i < 1000000; ++i)
      m_dummy++;

    m_timer.tick();

    // Then
    auto dt = m_timer.getDeltaTime();
    auto tt = m_timer.getTotalTime();
    EXPECT_NEAR(dt, 0.002f, 0.001f); 
    EXPECT_NEAR(tt, 0.004f, 0.001f); 
  }

  TEST_F(FGameTimerTest, multipleTicksWithoutWorkProduceVerySmallDelta)
{
  // Given
  m_timer.reset();
  m_timer.start();

  // When
  m_timer.tick();
  m_timer.tick();

  // Then
  EXPECT_GE(m_timer.getDeltaTime(), 0.0f);
  EXPECT_LE(m_timer.getDeltaTime(), 0.001f);
}

TEST_F(FGameTimerTest, totalTimeMonotonicWhileRunning)
{
  // Given
  m_timer.reset();
  m_timer.start();

  // When
  m_timer.tick();
  for (int32 i = 0; i < 500000; ++i) m_dummy++;
  m_timer.tick();
  float t1 = m_timer.getTotalTime();
  for (int32 i = 0; i < 500000; ++i) m_dummy++;
  m_timer.tick();
  float t2 = m_timer.getTotalTime();

  // Then
  EXPECT_GT(t1, 0.0f);
  EXPECT_GT(t2, t1);
}

TEST_F(FGameTimerTest, stopPreventsTotalTimeGrowth)
{
  // Given
  m_timer.reset();
  m_timer.start();
  m_timer.tick();

  // When
  for (int32 i = 0; i < 500000; ++i) m_dummy++;
  m_timer.tick();
  float beforeStop = m_timer.getTotalTime();

  m_timer.stop();
  for (int32 i = 0; i < 1000000; ++i) m_dummy++; 
  m_timer.tick();

  // Then
  EXPECT_NEAR(m_timer.getDeltaTime(), 0.0f, 1e-7f);
  EXPECT_NEAR(m_timer.getTotalTime(), beforeStop, 0.0005f);
}

TEST_F(FGameTimerTest, startWithoutPriorStopNoTimeJump)
{
  // Given
  m_timer.reset();
  m_timer.start();
  m_timer.tick();

  // When
  m_timer.start();
  for (int32 i = 0; i < 500000; ++i) m_dummy++;
  m_timer.tick();

  // Then
  EXPECT_GT(m_timer.getDeltaTime(), 0.0f);
  EXPECT_GT(m_timer.getTotalTime(), 0.0f);
}

TEST_F(FGameTimerTest, pauseAndResumeAccumulatesWithoutPausedTime)
{
  // Given
  m_timer.reset();
  m_timer.start();

  // When
  for (int32 i = 0; i < 500000; ++i) m_dummy++;
  m_timer.tick();
  float tBeforePause = m_timer.getTotalTime();

  m_timer.stop(); 
  for (int32 i = 0; i < 2000000; ++i) m_dummy++; 
  m_timer.tick(); 

  m_timer.start(); 
  for (int32 i = 0; i < 500000; ++i) m_dummy++;
  m_timer.tick();
  float tAfterResume = m_timer.getTotalTime();
    
  EXPECT_NEAR(m_timer.getDeltaTime(), 0.001f, 0.001f); 
  EXPECT_GT(tAfterResume, tBeforePause);
}

TEST_F(FGameTimerTest, repeatedStopCallsAreIdempotent)
{
  // Given
  m_timer.reset();
  m_timer.start();
  m_timer.tick();

  for (int32 i = 0; i < 300000; ++i) m_dummy++;
  m_timer.tick();
  float t1 = m_timer.getTotalTime();

  // When
  m_timer.stop();
  m_timer.stop();
  for (int32 i = 0; i < 1000000; ++i) m_dummy++;
  m_timer.tick();

  // Then
  EXPECT_NEAR(m_timer.getDeltaTime(), 0.0f, 1e-7f);
  EXPECT_NEAR(m_timer.getTotalTime(), t1, 0.0005f);
}

TEST_F(FGameTimerTest, repeatedStartAfterStopIsIdempotent)
{
  // Given
  m_timer.reset();
  m_timer.start();
  m_timer.tick();

  for (int32 i = 0; i < 300000; ++i) m_dummy++;
  m_timer.tick();

  m_timer.stop();

  // When
  m_timer.start();
  m_timer.start(); 
  for (int32 i = 0; i < 300000; ++i) m_dummy++;
  m_timer.tick();

  // Then
  EXPECT_GT(m_timer.getDeltaTime(), 0.0f);
}

TEST_F(FGameTimerTest, deltaIsZeroImmediatelyAfterResetUntilTick)
{
  // Given
  m_timer.reset();
  // Then
  EXPECT_NEAR(m_timer.getDeltaTime(), 0.0f, 1e-7f);

  // When
  m_timer.tick();
  // Then
  EXPECT_GE(m_timer.getDeltaTime(), 0.0f);
}

TEST_F(FGameTimerTest, multipleShortTicksAccumulateTotalTime)
{
  // Given
  m_timer.reset();
  m_timer.start();

  // When
  float total = 0.0f;
  for (int n = 0; n < 5; ++n)
  {
    m_timer.tick();
    for (int32 i = 0; i < 300000; ++i) m_dummy++;
    m_timer.tick();
    total += m_timer.getDeltaTime();
  }

  // Then
  EXPECT_NEAR(total, m_timer.getTotalTime(), 0.002f);
}

TEST_F(FGameTimerTest, deltaNonNegativeEvenIfClockAdjusts)
{
  // Given
  m_timer.reset();
  m_timer.start();
  m_timer.tick();

  // When
  m_timer.tick();

  // Then
  EXPECT_GE(m_timer.getDeltaTime(), 0.0f);
}
  
}