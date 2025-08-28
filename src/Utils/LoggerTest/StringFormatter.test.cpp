#include <gtest\gtest.h>

import MLogger;
import MMath;
import <source_location>;


namespace loggerTest
{
  struct FStringFormatter : public testing::Test
  {
    logger::CStringFormatter m_sf{};
  };

  TEST_F(FStringFormatter, chars)
  {
    m_sf.createLog("Str1");
    EXPECT_STREQ("Str1", m_sf.getLog());
  }

  TEST_F(FStringFormatter, multChars)
  {
    m_sf.createLog("Str ", "Str ", "Str");
    EXPECT_STREQ("Str Str Str", m_sf.getLog());
  }

  TEST_F(FStringFormatter, string)
  {
    m_sf.createLog(std::string{"Str"});
    EXPECT_STREQ("Str", m_sf.getLog());
  }

  TEST_F(FStringFormatter, multString)
  {
    std::string st{"Str"};
    m_sf.createLog(std::string{"Str"}, st);
    EXPECT_STREQ("StrStr", m_sf.getLog());
  }

  TEST_F(FStringFormatter, intTest)
  {
    m_sf.createLog(1000001);
    EXPECT_STREQ("1000001", m_sf.getLog());
  }

  TEST_F(FStringFormatter, floatTest)
  {
    float f = 1.666660f;
    m_sf.createLog(f);
    EXPECT_STREQ("1.666660", m_sf.getLog());
  }

  TEST_F(FStringFormatter, doubleTest)
  {
    double d = 1.555550;
    m_sf.createLog("d value is: ", d);
    EXPECT_STREQ("d value is: 1.555550", m_sf.getLog());
  }

  TEST_F(FStringFormatter, boolTest)
  {
    m_sf.createLog(true);
    EXPECT_STREQ(" TRUE ", m_sf.getLog());
  }

  TEST_F(FStringFormatter, boolTest2)
  {
    bool res = false;
    m_sf.createLog("res is:", res);
    EXPECT_STREQ("res is: FALSE ", m_sf.getLog());
  }

  TEST_F(FStringFormatter, pointer)
  {
    int* p = nullptr;
    m_sf.createLog(p);
    EXPECT_STREQ(" is nullptr ", m_sf.getLog());
  }

  TEST_F(FStringFormatter, uniquePtrNull)
  {
    std::unique_ptr<int> p = nullptr;
    m_sf.createLog("pointer: ", p.get());
    EXPECT_STREQ("pointer:  is nullptr ", m_sf.getLog());
  }

  TEST_F(FStringFormatter, uniquePtrValid)
  {
    std::unique_ptr<int> upValid = std::make_unique<int>(1);
    m_sf.createLog(upValid.get());
    EXPECT_STRNE(" is nullptr ", m_sf.getLog());
  }

  TEST_F(FStringFormatter, wString)
  {
    std::wstring ws{L"ws"};
    m_sf.createLog(ws);
    EXPECT_STREQ("ws", m_sf.getLog());
  }

  TEST_F(FStringFormatter, wChar)
  {
    m_sf.createLog(L"ws");
    EXPECT_STREQ("ws", m_sf.getLog());
  }

  TEST_F(FStringFormatter, pair)
  {
    std::pair<int, int> pair{1, 2};
    m_sf.createLog("Pair is - ", pair, ", is fault");
    EXPECT_STREQ("Pair is - Key: 1, Value: 2, is fault", m_sf.getLog());
  }

  TEST_F(FStringFormatter, vec3ToString)
  {
    Vec3 v{1, 2, 3};
    m_sf.createLog("Vector v: ", v.toString());
    EXPECT_STREQ("Vector v: X: 1.000000 Y: 2.000000 Z: 3.000000", m_sf.getLog());
  }

  TEST_F(FStringFormatter, rotToString)
  {
    Rot r{90, 180, 270};
    m_sf.createLog(r.toString());
    EXPECT_STREQ("Pitch: 90.000000 Yaw: 180.000000 Roll: 270.000000", m_sf.getLog());
  }

  TEST_F(FStringFormatter, quatToString)
  {
    Quat q{90, 0, 0};
    m_sf.createLog(q.toString());
    EXPECT_STREQ("X: 0.707107 Y: 0.000000 Z: 0.000000 W: 0.707107", m_sf.getLog());
  }

  TEST_F(FStringFormatter, transToString)
  {
    Trans tr{Vec3{1.0f, 2.0f, 3.0f}, Quat{90.0f, 90.0f, 0.0f}, Vec3{1.0f, 1.0f, 1.0f}};
    m_sf.createLog(tr.toString());
    EXPECT_STREQ(
        "Location: X: 1.000000 Y: 2.000000 Z: 3.000000\nRotation: X: 0.500000 Y: 0.500000 Z: -0.500000 W: 0.500000\nScale: X: 1.000000 Y: 1.000000 Z: 1.000000",
        m_sf.getLog());
  }
}