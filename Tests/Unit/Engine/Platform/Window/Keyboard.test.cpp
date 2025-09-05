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
    EXPECT_TRUE(kbd.readChar().has_value());

    //when
    kbd.onKeyReleased('r');
    kbd.flushAll();

    // then
    EXPECT_FALSE(kbd.isKeyPressed('r'));
    EXPECT_TRUE(kbd.isKeyEmpty());
    EXPECT_FALSE(kbd.readChar().has_value());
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
    EXPECT_FALSE(event.has_value());
  }

  TEST_F(FKeyboardTest, readInvalidChar)
  {
    // when
    auto ch = kbd.readChar();

    // then
    EXPECT_FALSE(ch.has_value());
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
    EXPECT_EQ('a', event1.value().getCode());
    EXPECT_TRUE(event1.value().isPress());

    auto event2 = kbd.readKey();
    EXPECT_EQ('b', event2.value().getCode());
    EXPECT_TRUE(event2.value().isPress());

    auto event3 = kbd.readKey();
    EXPECT_EQ('a', event3.value().getCode());
    EXPECT_TRUE(event3.value().isRelease());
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

  TEST_F(FKeyboardTest, keyPressReleaseOrder)
  {
    kbd.onKeyPressed('q');
    kbd.onKeyReleased('q');

    ASSERT_EQ(2, kbd.curKeyBufferSize());

    auto e1 = kbd.readKey();
    ASSERT_TRUE(e1.has_value());
    EXPECT_TRUE(e1->isPress());
    EXPECT_EQ('q', e1->getCode());

    auto e2 = kbd.readKey();
    ASSERT_TRUE(e2.has_value());
    EXPECT_TRUE(e2->isRelease());
    EXPECT_EQ('q', e2->getCode());
  }

  TEST_F(FKeyboardTest, repeatedReleaseIgnoredState)
  {
    kbd.onKeyPressed('e');
    kbd.onKeyReleased('e');
    kbd.onKeyReleased('e'); // extra release

    EXPECT_FALSE(kbd.isKeyPressed('e'));

    auto e1 = kbd.readKey();
    auto e2 = kbd.readKey();
    auto e3 = kbd.readKey();

    ASSERT_TRUE(e1.has_value());
    ASSERT_TRUE(e2.has_value());
    EXPECT_FALSE(e3.has_value()); // no third event expected with current implementation
  }

  TEST_F(FKeyboardTest, charAndKeyIndependentQueues)
  {
    kbd.onKeyPressed('a');
    kbd.onChar('a');
    kbd.onKeyReleased('a');
    kbd.onChar('b');

    EXPECT_EQ(2, kbd.curKeyBufferSize());
    EXPECT_EQ(2, kbd.curCharBufferSize());

    auto k1 = kbd.readKey();
    auto c1 = kbd.readChar();
    auto k2 = kbd.readKey();
    auto c2 = kbd.readChar();

    ASSERT_TRUE(k1.has_value());
    ASSERT_TRUE(k2.has_value());
    EXPECT_EQ('a', k1->getCode());
    EXPECT_TRUE(k1->isPress());
    EXPECT_EQ('a', k2->getCode());
    EXPECT_TRUE(k2->isRelease());

    ASSERT_TRUE(c1.has_value());
    ASSERT_TRUE(c2.has_value());
    EXPECT_EQ('a', c1.value());
    EXPECT_EQ('b', c2.value());
  }

  TEST_F(FKeyboardTest, keyBufferTrimDropsOldest)
  {
    const int32 maxSize = kbd.maxBufferSize();
    for (int32 i = 0; i < maxSize + 3; ++i)
      kbd.onKeyPressed(static_cast<unsigned char>(i));

    EXPECT_EQ(maxSize, kbd.curKeyBufferSize());

    auto first = kbd.readKey();
    ASSERT_TRUE(first.has_value());
    EXPECT_EQ(static_cast<unsigned char>(3), first->getCode());
  }

  TEST_F(FKeyboardTest, charBufferTrimDropsOldest)
  {
    const int32 maxSize = kbd.maxBufferSize();
    for (int32 i = 0; i < maxSize + 2; ++i)
      kbd.onChar(static_cast<char>(i));

    EXPECT_EQ(maxSize, kbd.curCharBufferSize());

    auto c = kbd.readChar();
    ASSERT_TRUE(c.has_value());
    EXPECT_EQ(static_cast<char>(2), c.value());
  }

  TEST_F(FKeyboardTest, interleavedReads)
  {
    kbd.onKeyPressed('k');
    kbd.onChar('1');
    auto k1 = kbd.readKey();
    auto c1 = kbd.readChar();
    EXPECT_TRUE(k1.has_value());
    EXPECT_TRUE(c1.has_value());
    EXPECT_TRUE(k1->isPress());
    EXPECT_EQ('k', k1->getCode());
    EXPECT_EQ('1', c1.value());

    auto k2 = kbd.readKey();
    auto c2 = kbd.readChar();
    EXPECT_FALSE(k2.has_value());
    EXPECT_FALSE(c2.has_value());
  }

  TEST_F(FKeyboardTest, autoRepeatPressGeneratesMultiplePressEvents)
  {
    kbd.enableAutoRepeat();
    kbd.onKeyPressed('r');
    kbd.onKeyPressed('r');
    kbd.onKeyPressed('r');

    EXPECT_TRUE(kbd.isKeyPressed('r'));
    EXPECT_EQ(3, kbd.curKeyBufferSize());

    auto e1 = kbd.readKey();
    auto e2 = kbd.readKey();
    auto e3 = kbd.readKey();
    ASSERT_TRUE(e1.has_value());
    ASSERT_TRUE(e2.has_value());
    ASSERT_TRUE(e3.has_value());
    EXPECT_TRUE(e1->isPress());
    EXPECT_TRUE(e2->isPress());
    EXPECT_TRUE(e3->isPress());
  }

  TEST_F(FKeyboardTest, noAutoRepeatPressGeneratesSinglePress)
  {
    kbd.disableAutoRepeat();
    kbd.onKeyPressed('t');
    kbd.onKeyPressed('t');

    EXPECT_TRUE(kbd.isKeyPressed('t'));
    EXPECT_EQ(1, kbd.curKeyBufferSize());

    auto e1 = kbd.readKey();
    auto e2 = kbd.readKey();
    ASSERT_TRUE(e1.has_value());
    EXPECT_FALSE(e2.has_value());
    EXPECT_TRUE(e1->isPress());
    EXPECT_EQ('t', e1->getCode());
  }

  TEST_F(FKeyboardTest, autoRepeatDoesNotAffectRelease)
  {
    kbd.enableAutoRepeat();
    kbd.onKeyPressed('u');
    kbd.onKeyReleased('u');
    kbd.onKeyReleased('u'); // redundant release

    EXPECT_FALSE(kbd.isKeyPressed('u'));

    auto e1 = kbd.readKey();
    auto e2 = kbd.readKey();
    auto e3 = kbd.readKey();

    ASSERT_TRUE(e1.has_value());
    ASSERT_TRUE(e2.has_value());
    EXPECT_FALSE(e3.has_value());
    EXPECT_TRUE(e1->isPress());
    EXPECT_TRUE(e2->isRelease());
  }

  TEST_F(FKeyboardTest, clearStateResetsKeysAndBuffersButKeepsAutoRepeat)
  {
    kbd.enableAutoRepeat();
    kbd.onKeyPressed('m');
    kbd.onChar('x');

    EXPECT_TRUE(kbd.isKeyPressed('m'));
    EXPECT_FALSE(kbd.isKeyEmpty());
    EXPECT_FALSE(kbd.isCharEmpty());
    EXPECT_TRUE(kbd.isAutoRepeatEnabled());

    kbd.clearState();

    EXPECT_FALSE(kbd.isKeyPressed('m'));
    EXPECT_TRUE(kbd.isKeyEmpty());
    EXPECT_TRUE(kbd.isCharEmpty());
    EXPECT_TRUE(kbd.isAutoRepeatEnabled());
  }

  TEST_F(FKeyboardTest, multipleKeysStateTracking)
  {
    kbd.onKeyPressed('a');
    kbd.onKeyPressed('b');
    kbd.onKeyPressed('c');
    kbd.onKeyReleased('b');

    EXPECT_TRUE(kbd.isKeyPressed('a'));
    EXPECT_FALSE(kbd.isKeyPressed('b'));
    EXPECT_TRUE(kbd.isKeyPressed('c'));
  }

  TEST_F(FKeyboardTest, readKeyEmptyReturnsNullopt)
  {
    EXPECT_TRUE(kbd.isKeyEmpty());
    auto e = kbd.readKey();
    EXPECT_FALSE(e.has_value());
  }

  TEST_F(FKeyboardTest, readCharEmptyReturnsNullopt)
  {
    EXPECT_TRUE(kbd.isCharEmpty());
    auto c = kbd.readChar();
    EXPECT_FALSE(c.has_value());
  }

  TEST_F(FKeyboardTest, flushKeyDoesNotChangeState)
  {
    kbd.onKeyPressed('p');
    EXPECT_TRUE(kbd.isKeyPressed('p'));
    kbd.flushKey();
    EXPECT_TRUE(kbd.isKeyEmpty());
    EXPECT_TRUE(kbd.isKeyPressed('p'));
  }

  TEST_F(FKeyboardTest, flushCharOnlyTouchesCharQueue)
  {
    kbd.onChar('c');
    kbd.onKeyPressed('v');

    EXPECT_FALSE(kbd.isCharEmpty());
    EXPECT_FALSE(kbd.isKeyEmpty());

    kbd.flushChar();

    EXPECT_TRUE(kbd.isCharEmpty());
    EXPECT_FALSE(kbd.isKeyEmpty());
    EXPECT_TRUE(kbd.isKeyPressed('v'));
  }

  TEST_F(FKeyboardTest, charQueueOrderPreserved)
  {
    kbd.onChar('a');
    kbd.onChar('b');
    kbd.onChar('c');

    auto c1 = kbd.readChar();
    auto c2 = kbd.readChar();
    auto c3 = kbd.readChar();

    ASSERT_TRUE(c1.has_value());
    ASSERT_TRUE(c2.has_value());
    ASSERT_TRUE(c3.has_value());

    EXPECT_EQ('a', c1.value());
    EXPECT_EQ('b', c2.value());
    EXPECT_EQ('c', c3.value());
  }
}