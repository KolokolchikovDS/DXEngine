#include "gtest/gtest.h"
import Engine.Foundation.EventSystem;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;
import <concepts>;

namespace eventSystemTest
{
  template <typename T>
    requires std::is_arithmetic_v<T>
  struct STestPoint
  {
    T m_x{};
    T m_y{};

    void add(int32 x, int32 y)
    {
      m_x += x;
      m_y += y;
    }

    void addF(float x, float y, float z)
    {
      m_x = x + z;
      m_y = y + z;
    }

    void addD(double x, double y)
    {
      m_x += x;
      m_y += y;
    }
  };
  
  struct FEventTest : public testing::Test
  {
  };
  
  TEST_F(FEventTest, isAttached)
  {
    // given
    STestPoint<int32> tp;
    // when
    auto eventHandler = createEventHandler(&getEventStorage().testEventInts, &tp, &STestPoint<int32>::add);
    // then
    EXPECT_TRUE(eventHandler.isAttached());
  }

  TEST_F(FEventTest, invokeInts)
  {
    //given
    STestPoint<int32> tp;
    auto eventHandler = createEventHandler(&getEventStorage().testEventInts, &tp, &STestPoint<int32>::add);
    //when
    getEventStorage().testEventInts.invokeAll(5, 10);
    //then
    EXPECT_EQ(tp.m_x, 5);
    EXPECT_EQ(tp.m_y, 10);
  }

  TEST_F(FEventTest, invokeFloats)
  {
    //given
    STestPoint<float> tp;
    auto eventHandler = createEventHandler(&getEventStorage().testEventFloats, &tp, &STestPoint<float>::addF);
    //when
    getEventStorage().testEventFloats.invokeAll(5.0f, 10.0f, 1.0f);
    //then
    EXPECT_FLOAT_EQ(tp.m_x, 6.0f);
    EXPECT_FLOAT_EQ(tp.m_y, 11.0f);
  }

  TEST_F(FEventTest, invokeDoubles)
  {
    //given
    STestPoint<double> tp;
    auto eventHandler = createEventHandler(&getEventStorage().testEventDoubles, &tp, &STestPoint<double>::addD);
    //when
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_DOUBLE_EQ(tp.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp.m_y, 10.0);
  }

  TEST_F(FEventTest, invokeWithCut)
  {
    //given
    STestPoint<int32> tp;
    auto eventHandler = createEventHandler(&getEventStorage().testEventInts, &tp, &STestPoint<int32>::add);
    //when
    getEventStorage().testEventInts.invokeAll(5.5, 10.5);
    //then
    EXPECT_EQ(tp.m_x, 5.0);
    EXPECT_EQ(tp.m_y, 10.0);
  }

  TEST_F(FEventTest, multiplyTimesInvoke)
  {
    //given
    STestPoint<double> tp;
    auto eventHandler = createEventHandler(&getEventStorage().testEventDoubles, &tp, &STestPoint<double>::addD);
    //when
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_DOUBLE_EQ(tp.m_x, 25.0);
    EXPECT_DOUBLE_EQ(tp.m_y, 50.0);
  }

  TEST_F(FEventTest, multiplySubsInvoke)
  {
    //given
    STestPoint<double> tp1;
    STestPoint<double> tp2;
    STestPoint<double> tp3;
    auto eventHandler1 = createEventHandler(&getEventStorage().testEventDoubles, &tp1, &STestPoint<double>::addD);
    auto eventHandler2 = createEventHandler(&getEventStorage().testEventDoubles, &tp2, &STestPoint<double>::addD);
    auto eventHandler3 = createEventHandler(&getEventStorage().testEventDoubles, &tp3, &STestPoint<double>::addD);
    //when
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp2.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp2.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp3.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp3.m_y, 10.0);
  }

  TEST_F(FEventTest, multiplySubsInvokeAfterDetach)
  {
    //given
    STestPoint<double> tp1;
    STestPoint<double> tp2;
    STestPoint<double> tp3;
    auto eventHandler1 = createEventHandler(&getEventStorage().testEventDoubles, &tp1, &STestPoint<double>::addD);
    auto eventHandler2 = createEventHandler(&getEventStorage().testEventDoubles, &tp2, &STestPoint<double>::addD);
    auto eventHandler3 = createEventHandler(&getEventStorage().testEventDoubles, &tp3, &STestPoint<double>::addD);
    //when
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp2.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp2.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp3.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp3.m_y, 10.0);
    //when
    eventHandler1.detach();
    eventHandler2.detach();
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp2.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp2.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp3.m_x, 10.0);
    EXPECT_DOUBLE_EQ(tp3.m_y, 20.0);
  }

  TEST_F(FEventTest, invokeAllDetachSubs)
  {
    //given
    STestPoint<double> tp1;
    STestPoint<double> tp2;
    STestPoint<double> tp3;
    auto eventHandler1 = createEventHandler(&getEventStorage().testEventDoubles, &tp1, &STestPoint<double>::addD);
    auto eventHandler2 = createEventHandler(&getEventStorage().testEventDoubles, &tp2, &STestPoint<double>::addD);
    auto eventHandler3 = createEventHandler(&getEventStorage().testEventDoubles, &tp3, &STestPoint<double>::addD);
    //when
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp2.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp2.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp3.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp3.m_y, 10.0);
    eventHandler1.detach();
    eventHandler2.detach();
    eventHandler3.detach();
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_FALSE(eventHandler1.isAttached());
    EXPECT_FALSE(eventHandler2.isAttached());
    EXPECT_FALSE(eventHandler3.isAttached());
    EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp2.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp2.m_y, 10.0);
    EXPECT_DOUBLE_EQ(tp3.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp3.m_y, 10.0);
  }

  TEST_F(FEventTest, multiplyDetach)
  {
    //given
    STestPoint<double> tp1;
    auto eventHandler1 = createEventHandler(&getEventStorage().testEventDoubles, &tp1, &STestPoint<double>::addD);
    //when
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
    //when
    eventHandler1.detach();
    eventHandler1.detach();
    eventHandler1.detach();
    eventHandler1.detach();
    eventHandler1.detach();
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_FALSE(eventHandler1.isAttached());
    EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
  }

  TEST_F(FEventTest, autoDetach)
  {
    //given
    STestPoint<double> tp1;
    {
      auto eventHandler1 = createEventHandler(&getEventStorage().testEventDoubles, &tp1, &STestPoint<double>::addD);
      //when
      getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
      //then
      EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
      EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
    }
    //when
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_DOUBLE_EQ(tp1.m_x, 5.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 10.0);
  }

  TEST_F(FEventTest, size)
  {
    //given
    STestPoint<double> tp1;
    STestPoint<double> tp2;
    //when
    auto eventHandler1 = createEventHandler(&getEventStorage().testEventDoubles, &tp1, &STestPoint<double>::addD);
    auto eventHandler2 = createEventHandler(&getEventStorage().testEventDoubles, &tp2, &STestPoint<double>::addD);
    //then
    EXPECT_EQ(getEventStorage().testEventDoubles.size(), 2);
  }

  TEST_F(FEventTest, eventClear)
  {
    //given
    STestPoint<double> tp1;
    STestPoint<double> tp2;
    //when
    auto eventHandler1 = createEventHandler(&getEventStorage().testEventDoubles, &tp1, &STestPoint<double>::addD);
    auto eventHandler2 = createEventHandler(&getEventStorage().testEventDoubles, &tp2, &STestPoint<double>::addD);
    //then
    EXPECT_EQ(getEventStorage().testEventDoubles.size(), 2);
    //when
    getEventStorage().testEventDoubles.clear();
    getEventStorage().testEventDoubles.invokeAll(5.0, 10.0);
    //then
    EXPECT_TRUE(getEventStorage().testEventDoubles.isEmpty());
    EXPECT_EQ(getEventStorage().testEventDoubles.size(), 0);
    EXPECT_DOUBLE_EQ(tp1.m_x, 0.0);
    EXPECT_DOUBLE_EQ(tp1.m_y, 0.0);
  }

  TEST_F(FEventTest, invokeLambda)
  {
    //given
    int32 x       = 0;
    int32 y       = 0;
    auto lambda = [&x, &y](int32 ix, int32 iy)
    {
      x += ix;
      y += iy;
    };
    auto eventHandler1 = createEventHandler(&getEventStorage().testEventInts, lambda);
    //when
    getEventStorage().testEventInts.invokeAll(1, 3);
    //then
    EXPECT_EQ(x, 1);
    EXPECT_EQ(y, 3);
  }

  TEST_F(FEventTest, invokeFunctor)
  {
    //given
    static int32 staticVar1 = 0;
    static int32 staticVar2 = 0;
    struct SFunctor
    {
      void operator()(int32 a, int32 b) const
      {
        staticVar1 += a;
        staticVar2 += b;
      }
    };
    SFunctor functor;
    auto eventHandler1 = createEventHandler(&getEventStorage().testEventInts, functor);
    //when
    getEventStorage().testEventInts.invokeAll(3, 33);
    //then
    EXPECT_EQ(staticVar1, 3);
    EXPECT_EQ(staticVar2, 33);
  }

  TEST_F(FEventTest, multiplyCases)
  {
    //given
    STestPoint<int32> tp1;
    STestPoint<int32> tp2;
    STestPoint<int32> tp3;
    STestPoint<int32> tp4;
    STestPoint<int32> tp5;

    auto eventHandler1 = createEventHandler(&getEventStorage().testEventInts, &tp1, &STestPoint<int32>::add);
    auto eventHandler2 = createEventHandler(&getEventStorage().testEventInts, &tp2, &STestPoint<int32>::add);
    auto eventHandler3 = createEventHandler(&getEventStorage().testEventInts, &tp3, &STestPoint<int32>::add);
    auto eventHandler4 = createEventHandler(&getEventStorage().testEventInts, &tp4, &STestPoint<int32>::add);
    auto eventHandler5 = createEventHandler(&getEventStorage().testEventInts, &tp5, &STestPoint<int32>::add);
    //when
    getEventStorage().testEventInts.invokeAll(5, 10);
    getEventStorage().testEventInts.invokeAll(10, 15);
    //then
    EXPECT_EQ(tp1.m_x, 15);
    EXPECT_EQ(tp1.m_y, 25);
    EXPECT_EQ(tp2.m_x, 15);
    EXPECT_EQ(tp2.m_y, 25);
    EXPECT_EQ(tp3.m_x, 15);
    EXPECT_EQ(tp3.m_y, 25);
    EXPECT_EQ(tp4.m_x, 15);
    EXPECT_EQ(tp4.m_y, 25);
    EXPECT_EQ(tp5.m_x, 15);
    EXPECT_EQ(tp5.m_y, 25);
    eventHandler1.detach();
    eventHandler3.detach();
    eventHandler5.detach();
    getEventStorage().testEventInts.invokeAll(100, 100);
    //then
    EXPECT_EQ(tp1.m_x, 15);
    EXPECT_EQ(tp1.m_y, 25);
    EXPECT_EQ(tp2.m_x, 115);
    EXPECT_EQ(tp2.m_y, 125);
    EXPECT_EQ(tp3.m_x, 15);
    EXPECT_EQ(tp3.m_y, 25);
    EXPECT_EQ(tp4.m_x, 115);
    EXPECT_EQ(tp4.m_y, 125);
    EXPECT_EQ(tp5.m_x, 15);
    EXPECT_EQ(tp5.m_y, 25);
  }
}