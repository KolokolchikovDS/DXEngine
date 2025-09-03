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
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::Move, event.getType());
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
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::LPress, event1.getType());
    EXPECT_TRUE(event1.isLeftPressedE());

    // when
    mouse.onLeftIsReleased();

    // then
    EXPECT_FALSE(mouse.isLeftPressed());

    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::LRelease, event2.getType());
    EXPECT_FALSE(event2.isLeftPressedE());
  }

  TEST_F(FMouseTest, onRightPressAndRelease)
  {
    // when
    mouse.onRightIsPressed();

    // then
    EXPECT_TRUE(mouse.isRightPressed());

    auto event1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::RPress, event1.getType());
    EXPECT_TRUE(event1.isRightPressedE());

    // when
    mouse.onRightIsReleased();

    // then
    EXPECT_FALSE(mouse.isRightPressed());

    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::RRelease, event2.getType());
    EXPECT_FALSE(event2.isRightPressedE());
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
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::WheelUp, event1.getType());

    // when
    mouse.onWheelDown();

    // then
    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::WheelDown, event2.getType());
  }

  TEST_F(FMouseTest, onMouseEnterAndLeave)
  {
    // when
    mouse.onMouseEnter();

    // then
    EXPECT_TRUE(mouse.isInWindow());

    auto event1 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::Enter, event1.getType());

    // when
    mouse.onMouseLeave();

    // then
    EXPECT_FALSE(mouse.isInWindow());

    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::Leave, event2.getType());
  }

  TEST_F(FMouseTest, bufferOverflow)
  {
    // when
    for (int32 i = 0; i < mouse.maxBufferSize() + 5; ++i)
    {
      mouse.onMouseMove(i, i);
    }

    // then
    EXPECT_EQ(mouse.curBufferSize(), mouse.maxBufferSize()); // Buffer trimmed to max size
  }

  TEST_F(FMouseTest, readInvalidEvent)
  {
    // when
    auto event = mouse.read();

    // then
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::Invalid, event.getType());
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
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::Move, event1.getType());
    EXPECT_EQ(100, event1.getPosX());
    EXPECT_EQ(200, event1.getPosY());

    auto event2 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::LPress, event2.getType());
    EXPECT_TRUE(event2.isLeftPressedE());

    auto event3 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::RPress, event3.getType());
    EXPECT_TRUE(event3.isRightPressedE());

    auto event4 = mouse.read();
    EXPECT_EQ(wnd::CMouse::CMouseEvent::Type::WheelUp, event4.getType());
  }
}