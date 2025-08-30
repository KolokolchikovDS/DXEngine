#include "gtest/gtest.h"
import MEventSystem;
import MLogger;

namespace delegateTest
{
  struct STestPoint
  {
    int m_x{};
    int m_y{};

    EventHandler m_eventHandler = createEventHandler();

    void add(int x, int y)
    {
      m_x += x;
      m_y += y;
    }

    void addF(float x, float y)
    {
      m_x += x;
      m_y += y;
    }

    void addD(double x, double y)
    {
      m_x += x;
      m_y += y;
    }

    STestPoint() { m_eventHandler.attach("xEvent", this, &STestPoint::add); }
  };

  struct SStaticStruct
  {
    static inline int X = 100;
    static void ChangeStatic(int x) { X += x; }
  };

  struct FDelegateTests : public testing::Test
  {
    Event<int, int> dg = createDelegate<int, int>();
    Event<int> dg1     = createDelegate<int>();
    STestPoint pa{};
    STestPoint pb{};
    STestPoint pc{};

    FDelegateTests() {}
  };

  static inline int gVar = 0;

  void FreeFun(int x)
  {
    gVar += x;
  }

  TEST_F(FDelegateTests, isInitializedTest)
  {
    // when
    EventHandler eventHandler = createEventHandler("Event", &pa, &STestPoint::add);
    // then
    EXPECT_TRUE(eventHandler.isInitialized());
  }

  TEST_F(FDelegateTests, tryAttachDifferentTypes)
  {
    // given
    EventHandler eventHandler = createEventHandler("EventXXX", &pa, &STestPoint::add);
    EventHandler eventHandler1 = createEventHandler("EventXXX", &pb, &STestPoint::addF);
    // then
    EXPECT_EQ(getEventManager().getDelegate("EventXXX")->numAttachedFunc(), 2);
  }

  TEST_F(FDelegateTests, tryAttachDifferentTypes2)
  {
    // given
    EventHandler eventHandler = createEventHandler("EventXXXF", &pa, &STestPoint::add);
    EventHandler eventHandler1 = createEventHandler("EventXXXF", &pb, &STestPoint::addF);
    EventHandler eventHandler2 = createEventHandler("EventXXXF", &pb, &STestPoint::addD);
    // then
    EXPECT_EQ(getEventManager().getDelegate("EventXXXF")->numAttachedFunc(), 3);
  }

  TEST_F(FDelegateTests, tryInvokeDifferentTypes)
  {
    // given
    EventHandler eventHandler = createEventHandler("Ev1", &pa, &STestPoint::add);
    EventHandler eventHandler1 = createEventHandler("Ev1", &pa, &STestPoint::addF);
    EventHandler eventHandler2 = createEventHandler("Ev1", &pa, &STestPoint::addD);
    EXPECT_EQ(getEventManager().getDelegate("Ev1")->numAttachedFunc(), 3);
    //when
    getEventManager().invokeAllEventSubscribers("Ev1", 1.0, 2.0);
    //then
    EXPECT_EQ(pa.m_x, 3);
    EXPECT_EQ(pa.m_y, 6);
  }

  TEST_F(FDelegateTests, invokeOneMethodTest)
  {
    //given
    EventHandler eventHandler = createEventHandler("Event1", &pa, &STestPoint::add);
    EXPECT_TRUE(eventHandler.isInitialized());
    //when
    getEventManager().invokeAllEventSubscribers("Event1", 5, 10);
    //then
    EXPECT_EQ(pa.m_x, 5);
    EXPECT_EQ(pa.m_y, 10);
  }

  TEST_F(FDelegateTests, createEventFromEventManagerAndAttach)
  {
    //given
    getEventManager().createEvent<int, int>("Event2");
    EventHandler eventHandler = createEventHandler("Event2", &pa, &STestPoint::add);
    //when
    getEventManager().invokeAllEventSubscribers("Event2", 5, 10);
    getEventManager().invokeAllEventSubscribers("Event2", 5, 10);
    //then
    EXPECT_EQ(pa.m_x, 10);
    EXPECT_EQ(pa.m_y, 20);
  }

  TEST_F(FDelegateTests, callLambdaTest)
  {
    //given
    int res     = 0;
    auto lambda = [r = &res](int x) mutable
    {
      *r += x;
    };
    getEventManager().createEvent<int>("LambdaEvent");
    EventHandler eventHandler = createEventHandler("LambdaEvent", std::function<void(int)>{lambda});
    //when
    getEventManager().invokeAllEventSubscribers("LambdaEvent", 8);
    //then
    EXPECT_EQ(res, 8);
  }

  TEST_F(FDelegateTests, callLambdaTestWithOwnCreatingEvent)
  {
    //given
    float res1  = 10;
    auto lambda = [r = &res1](float x) mutable
    {
      *r = (*r) * x;
    };
    EventHandler eh = createEventHandler("LambdaEvent1", std::function<void(float)>{lambda});
    //when
    getEventManager().invokeAllEventSubscribers("LambdaEvent1", 2.0f);
    //then
    EXPECT_NEAR(res1, 20.0f, 0.0000001f);
  }

  TEST_F(FDelegateTests, callLambdaTestWithOwnCreatingEventDouble)
  {
    //given
    double res2  = 10;
    auto lambda = [r = &res2](double x) mutable
    {
      *r = (*r) * x;
    };
    EventHandler eh = createEventHandler("LambdaEvent1", std::function<void(double)>{lambda});
    //when
    getEventManager().invokeAllEventSubscribers("LambdaEvent1", 3.0);
    //then
    EXPECT_NEAR(res2, 30.0, 0.0000001);
  }

  TEST_F(FDelegateTests, callLambdaTestWithOwnCreatingEventDoubleRef)
  {
    //given
    double res2  = 10;
    auto lambda = [r = &res2](double x) mutable
    {
      *r = (*r) * x;
    };
    EventHandler eh = createEventHandler("LambdaEvent1", std::function<void(double)>{lambda});
    //when
    double pd = 2.5;
    getEventManager().invokeAllEventSubscribers("LambdaEvent1", pd);
    //then
    EXPECT_NEAR(res2, 25.0, 0.0000001);
  }

  TEST_F(FDelegateTests, callLambdaTestWithOwnCreatingEventDoubleMove)
  {
    //given
    double res2  = 10;
    auto lambda = [r = &res2](double x) mutable
    {
      *r = (*r) * x;
    };
    EventHandler eh = createEventHandler("LambdaEvent1", std::function<void(double)>{lambda});
    //when
    double pd = 4.5;
    getEventManager().invokeAllEventSubscribers("LambdaEvent1", std::move(pd));
    //then
    EXPECT_NEAR(res2, 45.0, 0.0000001);
  }
  
  TEST_F(FDelegateTests, delegateAttachAndInvoke)
  {
    auto lambda = [obj = &pa, func =  &STestPoint::add](int a, int b){ (obj->*func)(a, b);};
    auto ida = dg.attach(lambda);
    EXPECT_EQ(0, ida);
  
    dg.invokeAll(10, 20);
    EXPECT_EQ(10, pa.m_x);
    EXPECT_EQ(20, pa.m_y);
  
    auto lambda2 = [obj = &pb, func =  &STestPoint::add](int a, int b){ (obj->*func)(a, b);};
    auto idb = dg.attach(lambda2);
    EXPECT_EQ(1, idb);
  
    auto lambda3 = [obj = &pc, func =  &STestPoint::add](int a, int b){ (obj->*func)(a, b);};
    auto idc = dg.attach(lambda3);
    EXPECT_EQ(2, idc);
  
    dg.invokeAll(30, 50);
  
    EXPECT_EQ(40, pa.m_x);
    EXPECT_EQ(70, pa.m_y);
  
    EXPECT_EQ(30, pb.m_x);
    EXPECT_EQ(50, pb.m_y);
  
    EXPECT_EQ(30, pc.m_x);
    EXPECT_EQ(50, pc.m_y);
  
    dg.detach(ida);
    dg.invokeAll(10, 10);
  
    EXPECT_EQ(40, pa.m_x);
    EXPECT_EQ(70, pa.m_y);
  
    EXPECT_EQ(40, pb.m_x);
    EXPECT_EQ(60, pb.m_y);
  
    EXPECT_EQ(40, pc.m_x);
    EXPECT_EQ(60, pc.m_y);
  }
  
  TEST_F(FDelegateTests, staticTest)
  {
    auto id = dg1.attach(SStaticStruct::ChangeStatic);
    EXPECT_EQ(0, id);
  
    dg1.invokeAll(100);
  
    EXPECT_EQ(SStaticStruct::X, 200);
  }
  
  TEST_F(FDelegateTests, MultiplyAdded)
  {
    auto id = dg1.attach(SStaticStruct::ChangeStatic);
    EXPECT_EQ(0, id);
  
    auto id1 = dg1.attach(SStaticStruct::ChangeStatic);
    EXPECT_EQ(1, id1);
  
    auto id2 = dg1.attach(SStaticStruct::ChangeStatic);
    EXPECT_EQ(2, id2);
  
    auto id3 = dg1.attach(SStaticStruct::ChangeStatic);
    EXPECT_EQ(3, id3);
  
    auto id4 = dg1.attach(SStaticStruct::ChangeStatic);
    EXPECT_EQ(4, id4);
  
    dg1.invokeAll(100);
    EXPECT_EQ(SStaticStruct::X, 700);
  }
  
  TEST_F(FDelegateTests, freeFunction)
  {
    auto id = dg1.attach(FreeFun);
    EXPECT_EQ(0, id);
  
    dg1.invokeAll(999);
    EXPECT_EQ(999, gVar);
  }
  
  TEST_F(FDelegateTests, clearTest)
  {
    auto lambda = [obj = &pa, func =  &STestPoint::add](int a, int b){ (obj->*func)(a, b);};
    auto ida = dg.attach(lambda);
    EXPECT_EQ(0, ida);
  
    auto lambda2 = [obj = &pb, func =  &STestPoint::add](int a, int b){ (obj->*func)(a, b);};
    auto idb = dg.attach(lambda2);
    EXPECT_EQ(1, idb);
  
    EXPECT_FALSE(dg.isEmpty());
  
    dg.clear();
    EXPECT_TRUE(dg.isEmpty());
  
    dg.invokeAll(30, 50);
  
    EXPECT_EQ(0, pa.m_x);
    EXPECT_EQ(0, pa.m_y);
  
    EXPECT_EQ(0, pa.m_x);
    EXPECT_EQ(0, pa.m_y);
  }
  
  TEST_F(FDelegateTests, scopedEventHandlerTest)
  {
    getEventManager().createEvent("ZALUPA KONSKAYA");
    auto  sceh = createEventHandler("ZALUPA KONSKAYA", &pb, &STestPoint::add);
    getEventManager().invokeAllEventSubscribers("ZALUPA KONSKAYA", 100, 100);
    EXPECT_EQ(100, pb.m_x);
    EXPECT_EQ(100, pb.m_y);
  
    pa.m_eventHandler.attach("ZALUPA KONSKAYA", &pa, &STestPoint::add);
    getEventManager().invokeAllEventSubscribers("ZALUPA KONSKAYA", 100, 100);
    EXPECT_EQ(200, pb.m_x);
    EXPECT_EQ(200, pb.m_y);
    EXPECT_EQ(100, pa.m_x);
    EXPECT_EQ(100, pa.m_y);
  }
  
  TEST_F(FDelegateTests, scopedEventTestCtorPointInit)
  {
    STestPoint tpa;
    STestPoint tpb;
    STestPoint tpc;
    getEventManager().invokeAllEventSubscribers("xEvent", 100, 100);
    EXPECT_EQ(100, tpa.m_x);
    EXPECT_EQ(100, tpa.m_y);
    EXPECT_EQ(100, tpb.m_x);
    EXPECT_EQ(100, tpb.m_y);
    EXPECT_EQ(100, tpc.m_x);
    EXPECT_EQ(100, tpc.m_y);
  
    getEventManager().invokeAllEventSubscribers("xEvent", 100, 100);
    getEventManager().invokeAllEventSubscribers("xEvent", 100, 100);
    getEventManager().invokeAllEventSubscribers("xEvent", 100, 100);
    getEventManager().invokeAllEventSubscribers("xEvent", 100, 100);
    EXPECT_EQ(500, tpa.m_x);
    EXPECT_EQ(500, tpa.m_y);
    EXPECT_EQ(500, tpb.m_x);
    EXPECT_EQ(500, tpb.m_y);
    EXPECT_EQ(500, tpc.m_x);
    EXPECT_EQ(500, tpc.m_y);
  
    tpc.m_eventHandler.detach();
  
    getEventManager().invokeAllEventSubscribers("xEvent", 100, 100);
    EXPECT_EQ(600, tpa.m_x);
    EXPECT_EQ(600, tpa.m_y);
    EXPECT_EQ(600, tpb.m_x);
    EXPECT_EQ(600, tpb.m_y);
    EXPECT_EQ(500, tpc.m_x);
    EXPECT_EQ(500, tpc.m_y);
  }
  
  TEST_F(FDelegateTests, scopedEventTestScopedDeath)
  {
    {
      STestPoint tp;
      tp.m_eventHandler.attach("yEvent", &tp, &STestPoint::add);
      EXPECT_EQ(0, tp.m_x);
      EXPECT_EQ(0, tp.m_y);
      getEventManager().invokeAllEventSubscribers("yEvent", 100, 100);
      EXPECT_EQ(100, tp.m_x);
      EXPECT_EQ(100, tp.m_y);
    }
    EXPECT_NO_THROW(getEventManager().invokeAllEventSubscribers("yEvent", 100, 100));
  }
  
  TEST_F(FDelegateTests, scopedEventTestClearAll)
  {
    getEventManager().clearEvent("xEvent");
    getEventManager().invokeAllEventSubscribers("xEvent", 100, 100);
    EXPECT_EQ(0, pb.m_x);
    EXPECT_EQ(0, pb.m_y);
    EXPECT_EQ(0, pa.m_x);
    EXPECT_EQ(0, pa.m_y);
  }
  
  TEST_F(FDelegateTests, scopedEventTestMultiplyAttach)
  {
    STestPoint tp;
    auto res = tp.m_eventHandler.isInitialized();
    EXPECT_TRUE(res);
    tp.m_eventHandler.attach("Z", &tp, &STestPoint::add);
    tp.m_eventHandler.attach("X", &tp, &STestPoint::add);
    tp.m_eventHandler.attach("Y", &tp, &STestPoint::add);
    tp.m_eventHandler.attach("Y", &tp, &STestPoint::add);
    tp.m_eventHandler.attach("Y", &tp, &STestPoint::add);
    getEventManager().invokeAllEventSubscribers("Z", 100, 100);
    getEventManager().invokeAllEventSubscribers("X", 100, 100);
    getEventManager().invokeAllEventSubscribers("Y", 100, 100);
    EXPECT_EQ(100, tp.m_x);
    EXPECT_EQ(100, tp.m_y);
  
    auto res1 = tp.m_eventHandler.isInitialized();
    EXPECT_TRUE(res1);
  
    tp.m_eventHandler.detach();
    auto res2 = tp.m_eventHandler.isInitialized();
    EXPECT_FALSE(res2);
  }
  
  TEST_F(FDelegateTests, invokeNonExistentEvent)
  {
    EXPECT_NO_THROW(getEventManager().invokeAllEventSubscribers("NonExistentEvent", 10, 20));
  }
  
  TEST_F(FDelegateTests, scopedEventTestFreeFunc)
  {
    auto eventHandler = createEventHandler();
    eventHandler.attach("QWERTY", std::function(&FreeFun));
    EXPECT_EQ(gVar, 999);
  
    getEventManager().invokeAllEventSubscribers("QWERTY", 1);
    EXPECT_EQ(gVar, 1000);
  
    auto res = getEventManager().isEventEmpty("QWERTY");
    EXPECT_FALSE(res.value());
  
    getEventManager().clearEvent("QWERTY");
    getEventManager().invokeAllEventSubscribers("QWERTY", 1);
    EXPECT_EQ(gVar, 1000);
    auto res1 = getEventManager().isEventEmpty("QWERTY");
    EXPECT_TRUE(res1.value());
  }
  
}
