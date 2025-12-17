#include <gtest/gtest.h>
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;

namespace windowAppTest
{
  struct FMouseTest : public testing::Test
  {
    wnd::CMouse mouse;
    virtual void SetUp() override {}

    virtual void TearDown() override {}
  };

  TEST_F(FMouseTest, defaultState)
  {
    EXPECT_EQ(0, mouse.getPosX());
    EXPECT_EQ(0, mouse.getPosY());
    EXPECT_FALSE(mouse.isInWindow());
    EXPECT_FALSE(mouse.isLeftPressed());
    EXPECT_FALSE(mouse.isRightPressed());
    EXPECT_FALSE(mouse.isWheelPressed());
    EXPECT_TRUE(mouse.isEmpty());
  }

  TEST_F(FMouseTest, onMouseMove)
  {
    // when
    mouse.onMouseMove(100, 200);

    // then
    EXPECT_EQ(100, mouse.getPosX());
    EXPECT_EQ(200, mouse.getPosY());

    auto event = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, event.getType());
    EXPECT_EQ(100, event.getPosX());
    EXPECT_EQ(200, event.getPosY());
  }

  TEST_F(FMouseTest, onLeftPressAndRelease)
  {
    // when
    mouse.onLeftIsPressed();

    // then
    EXPECT_TRUE(mouse.isLeftPressed());

    auto event1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::LPress, event1.getType());
    EXPECT_TRUE(event1.isLeftPressed());

    // when
    mouse.onLeftIsReleased();

    // then
    EXPECT_FALSE(mouse.isLeftPressed());

    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::LRelease, event2.getType());
    EXPECT_FALSE(event2.isLeftPressed());
  }

  TEST_F(FMouseTest, onRightPressAndRelease)
  {
    // when
    mouse.onRightIsPressed();

    // then
    EXPECT_TRUE(mouse.isRightPressed());

    auto event1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::RPress, event1.getType());
    EXPECT_TRUE(event1.isRightPressed());

    // when
    mouse.onRightIsReleased();

    // then
    EXPECT_FALSE(mouse.isRightPressed());

    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::RRelease, event2.getType());
    EXPECT_FALSE(event2.isRightPressed());
  }

  TEST_F(FMouseTest, onWheelPressAndRelease)
  {
    // when
    mouse.onWheelIsPressed();

    // then
    EXPECT_TRUE(mouse.isWheelPressed());

    // when
    mouse.onWheelIsReleased();

    // then
    EXPECT_FALSE(mouse.isWheelPressed());
  }

  TEST_F(FMouseTest, onWheelUpAndDown)
  {
    // when
    mouse.onWheelUp();

    // then
    auto event1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelUp, event1.getType());

    // when
    mouse.onWheelDown();

    // then
    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelDown, event2.getType());
  }

  TEST_F(FMouseTest, onMouseEnterAndLeave)
  {
    // when
    mouse.onMouseEnter();

    // then
    EXPECT_TRUE(mouse.isInWindow());

    auto event1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Enter, event1.getType());

    // when
    mouse.onMouseLeave();

    // then
    EXPECT_FALSE(mouse.isInWindow());

    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Leave, event2.getType());
  }

  TEST_F(FMouseTest, bufferOverflow)
  {
    // when
    for (size_t i = 0; i < mouse.maxBufferSize() + 5; ++i)
    {
      mouse.onMouseMove(static_cast<int32>(i), static_cast<int32>(i));
    }

    // then
    EXPECT_EQ(mouse.curBufferSize(), mouse.maxBufferSize()); // Buffer trimmed to max size
  }

  TEST_F(FMouseTest, readInvalidEvent)
  {
    // when
    auto event = mouse.read();

    // then
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Invalid, event.getType());
    EXPECT_EQ(0, event.getPosX());
    EXPECT_EQ(0, event.getPosY());
  }

  TEST_F(FMouseTest, flushBuffer)
  {
    // when
    mouse.onMouseMove(100, 200);
    mouse.onLeftIsPressed();

    // then
    EXPECT_FALSE(mouse.isEmpty());

    // when
    mouse.flush();

    // then
    EXPECT_TRUE(mouse.isEmpty());
  }

  TEST_F(FMouseTest, multipleEvents)
  {
    // when
    mouse.onMouseMove(100, 200);
    mouse.onLeftIsPressed();
    mouse.onRightIsPressed();
    mouse.onWheelUp();

    // then
    auto event1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, event1.getType());
    EXPECT_EQ(100, event1.getPosX());
    EXPECT_EQ(200, event1.getPosY());

    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::LPress, event2.getType());
    EXPECT_TRUE(event2.isLeftPressed());

    auto event3 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::RPress, event3.getType());
    EXPECT_TRUE(event3.isRightPressed());

    auto event4 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelUp, event4.getType());
  }

  TEST_F(FMouseTest, moveDoesNotAffectButtons)
  {
    mouse.onMouseMove(10, 20);

    EXPECT_FALSE(mouse.isLeftPressed());
    EXPECT_FALSE(mouse.isRightPressed());
    EXPECT_FALSE(mouse.isWheelPressed());

    auto e = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, e.getType());
    EXPECT_FALSE(e.isLeftPressed());
    EXPECT_FALSE(e.isRightPressed());
  }

  TEST_F(FMouseTest, sequenceOrderIsPreserved)
  {
    mouse.onMouseMove(1, 2);
    mouse.onLeftIsPressed();
    mouse.onLeftIsReleased();
    mouse.onRightIsPressed();
    mouse.onRightIsReleased();
    mouse.onWheelIsPressed();
    mouse.onWheelIsReleased();
    mouse.onMouseEnter();
    mouse.onMouseLeave();

    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, mouse.read().getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::LPress, mouse.read().getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::LRelease, mouse.read().getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::RPress, mouse.read().getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::RRelease, mouse.read().getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::MPress, mouse.read().getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::MRelease, mouse.read().getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Enter, mouse.read().getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Leave, mouse.read().getType());
  }

  TEST_F(FMouseTest, multipleMovesKeepLatestPosition)
  {
    mouse.onMouseMove(5, 6);
    mouse.onMouseMove(7, 8);
    mouse.onMouseMove(9, 10);

    EXPECT_EQ(9, mouse.getPosX());
    EXPECT_EQ(10, mouse.getPosY());

    auto e1 = mouse.read();
    auto e2 = mouse.read();
    auto e3 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, e1.getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, e2.getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, e3.getType());
    EXPECT_EQ(9, e3.getPosX());
    EXPECT_EQ(10, e3.getPosY());
  }

  TEST_F(FMouseTest, bufferTrimDropsOldest)
  {
    auto maxSize = mouse.maxBufferSize();
    for (int32 i = 0; i < maxSize + 3; ++i)
      mouse.onMouseMove(i, i);

    EXPECT_EQ(mouse.curBufferSize(), maxSize);

    auto first = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, first.getType());
    EXPECT_EQ(3, first.getPosX());
    EXPECT_EQ(3, first.getPosY());
  }

  TEST_F(FMouseTest, readUntilEmptyThenInvalid)
  {
    mouse.onLeftIsPressed();
    auto res = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::LPress, res.getType());
    auto e = mouse.read();

    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Invalid, e.getType());
  }

  TEST_F(FMouseTest, flushResetsPendingButNotState)
  {
    mouse.onLeftIsPressed();
    EXPECT_TRUE(mouse.isLeftPressed());
    EXPECT_FALSE(mouse.isEmpty());

    mouse.flush();

    EXPECT_TRUE(mouse.isEmpty());
    EXPECT_TRUE(mouse.isLeftPressed());
  }
  
  TEST_F(FMouseTest, wheelDeltaAggregatesUp)
  {
    mouse.onWheelDelta(120);
    auto e1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelUp, e1.getType());
    EXPECT_TRUE(mouse.isEmpty());

    mouse.onWheelDelta(240);
    auto e2 = mouse.read();
    auto e3 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelUp, e2.getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelUp, e3.getType());
    EXPECT_TRUE(mouse.isEmpty());
  }

  TEST_F(FMouseTest, wheelDeltaAggregatesDown)
  {
    mouse.onWheelDelta(-120);
    auto e1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelDown, e1.getType());
    EXPECT_TRUE(mouse.isEmpty());

    mouse.onWheelDelta(-360);
    auto e2 = mouse.read();
    auto e3 = mouse.read();
    auto e4 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelDown, e2.getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelDown, e3.getType());
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelDown, e4.getType());
    EXPECT_TRUE(mouse.isEmpty());
  }

  TEST_F(FMouseTest, wheelDeltaCarryRemainsForPartial)
  {
    mouse.onWheelDelta(60);
    EXPECT_TRUE(mouse.isEmpty());

    mouse.onWheelDelta(59);
    EXPECT_TRUE(mouse.isEmpty());

    mouse.onWheelDelta(1);
    auto e = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::WheelUp, e.getType());
    EXPECT_TRUE(mouse.isEmpty());
  }

  TEST_F(FMouseTest, simultaneousButtonsStateCapturedInEventSnapshot)
  {
    mouse.onMouseMove(10, 20);
    mouse.onLeftIsPressed();
    mouse.onRightIsPressed();

    auto move = mouse.read();
    auto left = mouse.read();
    auto right = mouse.read();

    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, move.getType());
    EXPECT_FALSE(move.isLeftPressed());
    EXPECT_FALSE(move.isRightPressed());

    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::LPress, left.getType());
    EXPECT_TRUE(left.isLeftPressed());
    EXPECT_FALSE(left.isRightPressed());

    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::RPress, right.getType());
    EXPECT_TRUE(right.isLeftPressed());
    EXPECT_TRUE(right.isRightPressed());
  }

  TEST_F(FMouseTest, wheelPressReleaseGenerateEvents)
  {
    mouse.onWheelIsPressed();
    auto mp = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::MPress, mp.getType());

    mouse.onWheelIsReleased();
    auto mr = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::MRelease, mr.getType());
  }

  TEST_F(FMouseTest, bufferJustAtCapacity)
  {
    auto maxSize = mouse.maxBufferSize();
    for (size_t i = 0; i < maxSize; ++i)
      mouse.onMouseMove(static_cast<int32>(i), static_cast<int32>(i));

    EXPECT_EQ(mouse.curBufferSize(), maxSize);

    auto first = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, first.getType());
    EXPECT_EQ(0, first.getPosX());
    EXPECT_EQ(0, first.getPosY());
  }

  TEST_F(FMouseTest, interleavedEventsAndReads)
  {
    mouse.onMouseMove(1, 2);
    auto e1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Move, e1.getType());

    mouse.onLeftIsPressed();
    auto e2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::LPress, e2.getType());

    mouse.onRightIsPressed();
    auto e3 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::RPress, e3.getType());

    auto e4 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::EType::Invalid, e4.getType());
  }

  TEST_F(FMouseTest, positionSnapshotOnEvents)
  {
    mouse.onMouseMove(11, 22);
    mouse.onLeftIsPressed();
    mouse.onMouseMove(33, 44);
    mouse.onLeftIsReleased();

    auto move1 = mouse.read();
    auto lpress = mouse.read();
    auto move2 = mouse.read();
    auto lrelease = mouse.read();

    EXPECT_EQ(11, lpress.getPosX());
    EXPECT_EQ(22, lpress.getPosY());
    EXPECT_EQ(33, lrelease.getPosX());
    EXPECT_EQ(44, lrelease.getPosY());
  }
}