#include <gtest\gtest.h>

import StringFormatter;
import Math;
import <source_location>;


namespace loggerTest
{
  struct stringFormatter : public testing::Test
  {
    logger::CStringFormatter sf{};
  };

  TEST_F(stringFormatter, chars)
  {
    sf.createLog("Str1");
    EXPECT_STREQ("Str1", sf.getLog());
  }

  TEST_F(stringFormatter, multChars)
  {
    sf.createLog("Str ", "Str ", "Str");
    EXPECT_STREQ("Str Str Str", sf.getLog());
  }

  TEST_F(stringFormatter, string)
  {
    sf.createLog(std::string{"Str"});
    EXPECT_STREQ("Str", sf.getLog());
  }

  TEST_F(stringFormatter, multString)
  {
    std::string st{"Str"};
    sf.createLog(std::string{"Str"}, st);
    EXPECT_STREQ("StrStr", sf.getLog());
  }

  TEST_F(stringFormatter, intTest)
  {
    sf.createLog(1000001);
    EXPECT_STREQ("1000001", sf.getLog());
  }

  TEST_F(stringFormatter, floatTest)
  {
    float f = 1.666660f;
    sf.createLog(f);
    EXPECT_STREQ("1.666660", sf.getLog());
  }

  TEST_F(stringFormatter, doubleTest)
  {
    double d = 1.555550;
    sf.createLog("d value is: ", d);
    EXPECT_STREQ("d value is: 1.555550", sf.getLog());
  }

  TEST_F(stringFormatter, boolTest)
  {
    sf.createLog(true);
    EXPECT_STREQ(" TRUE ", sf.getLog());
  }

  TEST_F(stringFormatter, boolTest2)
  {
    bool res = false;
    sf.createLog("res is:", res);
    EXPECT_STREQ("res is: FALSE ", sf.getLog());
  }

  TEST_F(stringFormatter, pointer)
  {
    int* p = nullptr;
    sf.createLog(p);
    EXPECT_STREQ(" is nullptr ", sf.getLog());
  }

  TEST_F(stringFormatter, uniquePtrNull)
  {
    std::unique_ptr<int> p = nullptr;
    sf.createLog("pointer: ", p.get());
    EXPECT_STREQ("pointer:  is nullptr ", sf.getLog());
  }

  TEST_F(stringFormatter, uniquePtrValid)
  {
    std::unique_ptr<int> upValid = std::make_unique<int>(1);
    sf.createLog(upValid.get());
    EXPECT_STRNE(" is nullptr ", sf.getLog());
  }

  TEST_F(stringFormatter, wString)
  {
    std::wstring ws{L"ws"};
    sf.createLog(ws);
    EXPECT_STREQ("ws", sf.getLog());
  }

  TEST_F(stringFormatter, wChar)
  {
    sf.createLog(L"ws");
    EXPECT_STREQ("ws", sf.getLog());
  }

  TEST_F(stringFormatter, pair)
  {
    std::pair<int, int> pair{1, 2};
    sf.createLog("Pair is - ", pair, ", is fault");
    EXPECT_STREQ("Pair is - Key: 1, Value: 2, is fault", sf.getLog());
  }

  TEST_F(stringFormatter, vec3ToString)
  {
    Vec3 v{1, 2, 3};
    sf.createLog("Vector v: ", v.toString());
    EXPECT_STREQ("Vector v: X: 1.000000 Y: 2.000000 Z: 3.000000", sf.getLog());
  }

  TEST_F(stringFormatter, rotToString)
  {
    Rot r{90, 180, 270};
    sf.createLog(r.toString());
    EXPECT_STREQ("Pitch: 90.000000 Yaw: 180.000000 Roll: 270.000000", sf.getLog());
  }

  TEST_F(stringFormatter, quatToString)
  {
    Quat q{90, 0, 0};
    sf.createLog(q.toString());
    EXPECT_STREQ("X: 0.707107 Y: 0.000000 Z: 0.000000 W: 0.707107", sf.getLog());
  }

  TEST_F(stringFormatter, transToString)
  {
    Trans tr{Vec3{1.0f, 2.0f, 3.0f}, Quat{90.0f, 90.0f, 0.0f}, Vec3{1.0f, 1.0f, 1.0f}};
    sf.createLog(tr.toString());
    EXPECT_STREQ(
        "Location: X: 1.000000 Y: 2.000000 Z: 3.000000\nRotation: X: 0.500000 Y: 0.500000 Z: -0.500000 W: 0.500000\nScale: X: 1.000000 Y: 1.000000 Z: 1.000000",
        sf.getLog());
  }
}