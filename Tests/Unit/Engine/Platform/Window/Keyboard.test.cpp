#include <gtest/gtest.h>

import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;

namespace windowAppTest
{
  struct FKeyboardTest : public testing::Test
  {
    wnd::CKeyboard kbd;
    virtual void SetUp() override {}

    virtual void TearDown() override {}
  };

  TEST_F(FKeyboardTest, defaultState)
  {
    EXPECT_TRUE(kbd.isKeyEmpty());
    EXPECT_TRUE(kbd.isCharEmpty());
    EXPECT_FALSE(kbd.isAutoRepeatEnabled());
  }

  TEST_F(FKeyboardTest, onKeyPressed)
  {
    // when
    kbd.onKeyPressed('r');

    //then
    EXPECT_TRUE(kbd.isKeyPressed('r'));
    EXPECT_FALSE(kbd.isKeyPressed('w'));
    EXPECT_FALSE(kbd.isKeyEmpty());

    // when
    kbd.onKeyReleased('r');

    //then
    EXPECT_FALSE(kbd.isKeyPressed('r'));
    EXPECT_FALSE(kbd.isKeyPressed('w'));
  }

  TEST_F(FKeyboardTest, onChar)
  {
    //when
    kbd.onChar('r');

    // then
    EXPECT_FALSE(kbd.isCharEmpty());
    EXPECT_EQ('r', kbd.readChar());
  }


  TEST_F(FKeyboardTest, flush)
  {
    //when
    kbd.onChar('r');
    kbd.onKeyPressed('r');

    // then
    EXPECT_TRUE(kbd.isKeyPressed('r'));
    EXPECT_FALSE(kbd.isKeyEmpty());

    EXPECT_FALSE(kbd.isCharEmpty());
    EXPECT_EQ('r', kbd.readChar());

    //when
    kbd.onKeyReleased('r');
    kbd.flushAll();

    // then
    EXPECT_FALSE(kbd.isKeyPressed('r'));
    EXPECT_TRUE(kbd.isKeyEmpty());
    EXPECT_EQ('\0', kbd.readChar());
    EXPECT_TRUE(kbd.isCharEmpty());
  }

  TEST_F(FKeyboardTest, autoRepeatEnableDisable)
  {
    // when
    kbd.enableAutoRepeat();
    EXPECT_TRUE(kbd.isAutoRepeatEnabled());

    // when
    kbd.disableAutoRepeat();
    EXPECT_FALSE(kbd.isAutoRepeatEnabled());
  }

  TEST_F(FKeyboardTest, autoRepeatBehavior)
  {
    // when
    kbd.enableAutoRepeat();
    kbd.onKeyPressed('a');
    kbd.onKeyPressed('a'); // Simulate repeated press

    // then
    EXPECT_EQ(2, kbd.curKeyBufferSize()); // Two events in buffer due to auto-repeat
    EXPECT_TRUE(kbd.isKeyPressed('a'));

    // when
    wnd::CKeyboard kbd1;
    kbd1.disableAutoRepeat();
    kbd1.flushKey();
    kbd1.onKeyPressed('a');
    kbd1.onKeyPressed('a'); // Repeated press ignored

    // then
    EXPECT_EQ(1, kbd1.curKeyBufferSize()); // Only one event in buffer
    EXPECT_TRUE(kbd1.isKeyPressed('a'));
  }

  TEST_F(FKeyboardTest, readInvalidKey)
  {
    // when
    auto event = kbd.readKey();

    // then
    EXPECT_TRUE(event.isInvalid());
    EXPECT_EQ(0u, event.getCode());
  }

  TEST_F(FKeyboardTest, readInvalidChar)
  {
    // when
    char ch = kbd.readChar();

    // then
    EXPECT_EQ('\0', ch);
  }

  TEST_F(FKeyboardTest, clearState)
  {
    // when
    kbd.onKeyPressed('a');
    kbd.onChar('b');
    kbd.enableAutoRepeat();

    // then
    EXPECT_TRUE(kbd.isKeyPressed('a'));
    EXPECT_FALSE(kbd.isCharEmpty());
    EXPECT_TRUE(kbd.isAutoRepeatEnabled());

    // when
    kbd.clearState();
    kbd.flushAll();

    // then
    EXPECT_FALSE(kbd.isKeyPressed('a'));
    EXPECT_TRUE(kbd.isKeyEmpty());
    EXPECT_TRUE(kbd.isCharEmpty());
    EXPECT_TRUE(kbd.isAutoRepeatEnabled());
  }

  TEST_F(FKeyboardTest, multipleKeyEvents)
  {
    // when
    kbd.onKeyPressed('a');
    kbd.onKeyPressed('b');
    kbd.onKeyReleased('a');

    // then
    EXPECT_TRUE(kbd.isKeyPressed('b'));
    EXPECT_FALSE(kbd.isKeyPressed('a'));

    auto event1 = kbd.readKey();
    EXPECT_EQ('a', event1.getCode());
    EXPECT_TRUE(event1.isPress());

    auto event2 = kbd.readKey();
    EXPECT_EQ('b', event2.getCode());
    EXPECT_TRUE(event2.isPress());

    auto event3 = kbd.readKey();
    EXPECT_EQ('a', event3.getCode());
    EXPECT_TRUE(event3.isRelease());
  }

  TEST_F(FKeyboardTest, multipleCharEvents)
  {
    // when
    kbd.onChar('x');
    kbd.onChar('y');
    kbd.onChar('z');

    // then
    EXPECT_EQ('x', kbd.readChar());
    EXPECT_EQ('y', kbd.readChar());
    EXPECT_EQ('z', kbd.readChar());
    EXPECT_TRUE(kbd.isCharEmpty());
  }

  TEST_F(FKeyboardTest, bufferOverflow)
  {
    // when
    kbd.enableAutoRepeat();
    for (int32 i = 0; i < kbd.maxBufferSize() + 5; ++i)
    {
      kbd.onKeyPressed('w');
      kbd.onChar('w');
    }

    // then
    EXPECT_EQ(kbd.curKeyBufferSize(), kbd.maxBufferSize());
    EXPECT_EQ(kbd.curCharBufferSize(), kbd.maxBufferSize());
  }
}