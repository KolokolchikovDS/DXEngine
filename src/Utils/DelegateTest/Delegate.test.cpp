#include "gtest/gtest.h"
import MDelegate;
import MEventManager;
import MScopedEventHandler;


namespace delegateTest
{
  struct STestPoint
  {
    int m_x{};
    int m_y{};

    delegate::CScopedEventHandler m_eventHandler;

    void add(int x, int y)
    {
      m_x += x;
      m_y += y;
    }

    STestPoint() { m_eventHandler.attach("xEvent", this, &STestPoint::add); }
  };

  struct StaticStruct
  {
    static inline int X = 100;
    static void ChangeStatic(int x) { X += x; }
  };

  struct FDelegateTests : public testing::Test
  {
    delegate::CDelegate<int, int> dg;
    delegate::CDelegate<int> dg1;
    STestPoint pa;
    STestPoint pb;
    STestPoint pc;

    FDelegateTests() {}
  };

  static inline int gVar = 0;

  void FreeFun(int x)
  {
    gVar += x;
  }


  TEST_F(FDelegateTests, delegateAttachAndInvoke)
  {
    auto ida = dg.attach(&pa, &STestPoint::add);
    EXPECT_EQ(0, ida);

    dg.invokeAll(10, 20);
    EXPECT_EQ(10, pa.m_x);
    EXPECT_EQ(20, pa.m_y);

    auto idb = dg.attach(&pb, &STestPoint::add);
    EXPECT_EQ(1, idb);

    auto idc = dg.attach(&pc, &STestPoint::add);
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
    auto id = dg1.attach(StaticStruct::ChangeStatic);
    EXPECT_EQ(0, id);

    dg1.invokeAll(100);

    EXPECT_EQ(StaticStruct::X, 200);
  }

  TEST_F(FDelegateTests, MultiplyAdded)
  {
    auto id = dg1.attach(StaticStruct::ChangeStatic);
    EXPECT_EQ(0, id);

    auto id1 = dg1.attach(StaticStruct::ChangeStatic);
    EXPECT_EQ(1, id1);

    auto id2 = dg1.attach(StaticStruct::ChangeStatic);
    EXPECT_EQ(2, id2);

    auto id3 = dg1.attach(StaticStruct::ChangeStatic);
    EXPECT_EQ(3, id3);

    auto id4 = dg1.attach(StaticStruct::ChangeStatic);
    EXPECT_EQ(4, id4);

    dg1.invokeAll(100);
    EXPECT_EQ(StaticStruct::X, 700);
  }

  TEST_F(FDelegateTests, FreeFunction)
  {
    auto id = dg1.attach(FreeFun);
    EXPECT_EQ(0, id);

    dg1.invokeAll(999);
    EXPECT_EQ(999, gVar);
  }

  TEST_F(FDelegateTests, clearTest)
  {
    auto ida = dg.attach(&pa, &STestPoint::add);
    EXPECT_EQ(0, ida);

    auto idb = dg.attach(&pb, &STestPoint::add);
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
    delegate::CScopedEventHandler sceh{"ZALUPA KONSKAYA", &pb, &STestPoint::add};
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
    delegate::CScopedEventHandler eventHandler;
    eventHandler.attach("QWERTY", &FreeFun);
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
