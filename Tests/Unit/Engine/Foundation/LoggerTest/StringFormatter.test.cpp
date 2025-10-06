#include <gtest\gtest.h>

import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import <source_location>;


namespace loggerTest
{
  struct FStringFormatter : public testing::Test
  {
  };

  TEST_F(FStringFormatter, chars)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog("Str1");
    // then
    EXPECT_STREQ("Str1", m_sf.getLog());
  }

  TEST_F(FStringFormatter, multChars)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog("Str ", "Str ", "Str");
    // then
    EXPECT_STREQ("Str Str Str", m_sf.getLog());
  }

  TEST_F(FStringFormatter, string)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog(FString{"Str"});
    // then
    EXPECT_STREQ("Str", m_sf.getLog());
  }

  TEST_F(FStringFormatter, multString)
  {
    // given
    auto& m_sf = getStringFormatter();
    FString st{"Str"};
    // when
    m_sf.createLog(FString{"Str"}, st);
    // then
    EXPECT_STREQ("StrStr", m_sf.getLog());
  }

  TEST_F(FStringFormatter, intTest)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog(1000001);
    // then
    EXPECT_STREQ("1000001", m_sf.getLog());
  }

  TEST_F(FStringFormatter, floatTest)
  {
    // given
    auto& m_sf = getStringFormatter();
    float f    = 1.666660f;
    // when
    m_sf.createLog(f);
    // then
    EXPECT_STREQ("1.66666", m_sf.getLog());
  }

  TEST_F(FStringFormatter, doubleTest)
  {
    // given
    auto& m_sf = getStringFormatter();
    double d   = 1.555550;
    // when
    m_sf.createLog("d value is: ", d);
    // then
    EXPECT_STREQ("d value is: 1.55555", m_sf.getLog());
  }

  TEST_F(FStringFormatter, boolTest)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog(true);
    // then
    EXPECT_STREQ("true", m_sf.getLog());
  }

  TEST_F(FStringFormatter, boolTest2)
  {
    // given
    auto& m_sf = getStringFormatter();
    bool res   = false;
    // when
    m_sf.createLog("res is:", res);
    // then
    EXPECT_STREQ("res is:false", m_sf.getLog());
  }

  TEST_F(FStringFormatter, pointer)
  {
    // given
    auto& m_sf = getStringFormatter();
    int32* p   = nullptr;
    // when
    m_sf.createLog(p);
    // then
    EXPECT_STREQ("null", m_sf.getLog());
  }

  TEST_F(FStringFormatter, uniquePtrNull)
  {
    // given
    auto& m_sf               = getStringFormatter();
    std::unique_ptr<int32> p = nullptr;
    // when
    m_sf.createLog("pointer: ", p.get());
    // then
    EXPECT_STREQ("pointer: null", m_sf.getLog());
  }

  TEST_F(FStringFormatter, uniquePtrValid)
  {
    // given
    auto& m_sf                     = getStringFormatter();
    std::unique_ptr<int32> upValid = std::make_unique<int32>(1);
    // when
    m_sf.createLog(upValid.get());
    // then
    EXPECT_STRNE(" is nullptr ", m_sf.getLog());
  }

  TEST_F(FStringFormatter, wString)
  {
    // given
    auto& m_sf = getStringFormatter();
    std::wstring ws{L"ws"};
    // when
    m_sf.createLog(ws);
    // then
    EXPECT_STREQ("ws", m_sf.getLog());
  }

  TEST_F(FStringFormatter, wChar)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog(L"ws");
    // then
    EXPECT_STREQ("ws", m_sf.getLog());
  }

  TEST_F(FStringFormatter, pair)
  {
    // given
    auto& m_sf = getStringFormatter();
    std::pair<int32, int32> pair{1, 2};
    // when
    m_sf.createLog("Pair is - ", pair, ", is fault");
    // then
    EXPECT_STREQ("Pair is - Key: 1, Value: 2, is fault", m_sf.getLog());
  }

  TEST_F(FStringFormatter, vec3ToString)
  {
    // given
    auto& m_sf = getStringFormatter();
    Vec3 v{0, 252247, -300};
    // when
    m_sf.createLog("Vector v: ", v.toString());
    // then
    EXPECT_STREQ("Vector v: X: 0 Y: 252247 Z: -300", m_sf.getLog());
  }

  TEST_F(FStringFormatter, rotToString)
  {
    // given
    auto& m_sf = getStringFormatter();
    Rot r{90.00123456f, 180.0587f, 270.9954f};
    // when
    m_sf.createLog(r.toString());
    // then
    EXPECT_STREQ("Pitch: 90.001236 Yaw: 180.0587 Roll: 270.99539", m_sf.getLog());
  }

  TEST_F(FStringFormatter, quatToString)
  {
    // given
    auto& m_sf = getStringFormatter();
    Quat q{90, 0, 0};
    // when
    m_sf.createLog(q.toString());
    // then
    EXPECT_STREQ("X: 0.70710677 Y: 0 Z: 0 W: 0.70710671", m_sf.getLog());
  }

  TEST_F(FStringFormatter, transToString)
  {
    // given
    auto& m_sf = getStringFormatter();
    Transform tr{Vec3{1.3123f, 2.887f, 3.01111f}, Quat{90.077f, 90.0f, 0.0000001f}, Vec3{1.0f, 1.0f, 1.0f}};
    // when
    m_sf.createLog(tr.toString());
    // then
    EXPECT_STREQ(
        "Translation: X: 1.3123 Y: 2.8870001 Z: 3.0111101\nRotation: X: 0.50033587 Y: 0.49966386 Z: -0.50033587 W: 0.49966383\nScale: X: 1 Y: 1 Z: 1",
        m_sf.getLog());
  }

  TEST_F(FStringFormatter, myString)
  {
    // given
    auto& m_sf = getStringFormatter();
    FString str{"MyString"};
    // when
    m_sf.createLog(str);
    // then
    EXPECT_STREQ("MyString", m_sf.getLog());
  }

  TEST_F(FStringFormatter, myWString)
  {
    // given
    auto& m_sf = getStringFormatter();
    FWString str{L"MyWStringWWWWWWW"};
    // when
    m_sf.createLog(str);
    // then
    EXPECT_STREQ("MyWStringWWWWWWW", m_sf.getLog());
  }
  
  TEST_F(FStringFormatter, emptyStringAndNullCStr)
  {
    // given
    auto& m_sf = getStringFormatter();
    const char* nullC = nullptr;
    // when
    m_sf.createLog("", ":", nullC);
    // then
    EXPECT_STREQ(":null", m_sf.getLog());
  }

  TEST_F(FStringFormatter, stringViewWithEmbeddedNull)
  {
    // given
    auto& m_sf = getStringFormatter();
    const char raw[] = {'A','\0','B'};
    std::string_view sv(raw, 3);
    // when
    m_sf.createLog(sv);
    // then
    EXPECT_EQ(std::string_view(m_sf.getLog(), 3), sv);
  }

  TEST_F(FStringFormatter, negativeAndMinInt64)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog(int64_t{-123456789}, " ", std::numeric_limits<int64_t>::min());
    // then
    std::string expected = "-123456789 " + std::to_string(std::numeric_limits<int64_t>::min());
    EXPECT_STREQ(expected.c_str(), m_sf.getLog());
  }

  TEST_F(FStringFormatter, unsignedMaxAndSizeT)
  {
    // given
    auto& m_sf = getStringFormatter();
    auto umax = std::numeric_limits<uint64_t>::max();
    size_t sz = static_cast<size_t>(123456789ULL);
    // when
    m_sf.createLog(umax, " ", sz);
    // then
    std::string expected = std::to_string(umax) + " " + std::to_string(sz);
    EXPECT_STREQ(expected.c_str(), m_sf.getLog());
  }

  TEST_F(FStringFormatter, floatFormatsGeneralFixedScientific)
  {
    // given
    auto& m_sf = getStringFormatter();
    double v = 1234.5;
    // when
    m_sf.createLog(utils::toString(v, std::chars_format::general, 6), " | ",
                   utils::toString(v, std::chars_format::fixed, 2), " | ",
                   utils::toString(v, std::chars_format::scientific, 3));
    // then
    auto s = std::string(m_sf.getLog());
    EXPECT_NE(s.find("1234.5"), std::string::npos);
    EXPECT_NE(s.find("1234.50"), std::string::npos);
    EXPECT_TRUE(s.find("1.235e+03") != std::string::npos || s.find("1.234e+03") != std::string::npos);
  }

  TEST_F(FStringFormatter, floatSpecialValues)
  {
    // given
    auto& m_sf = getStringFormatter();
    double inf = std::numeric_limits<double>::infinity();
    double ninf = -std::numeric_limits<double>::infinity();
    double nanv = std::numeric_limits<double>::quiet_NaN();
    // when
    m_sf.createLog(inf, " ", ninf, " ", nanv);
    // then
    auto s = std::string(m_sf.getLog());
    EXPECT_FALSE(s.empty());
  }

  TEST_F(FStringFormatter, pointerHexFormattingNonNull)
  {
    // given
    auto& m_sf = getStringFormatter();
    int v = 42;
    void* p = &v;
    // when
    m_sf.createLog("ptr=", p);
    // then
    auto s = std::string(m_sf.getLog());
    EXPECT_NE(s.find("ptr=0x"), std::string::npos);
  }

  TEST_F(FStringFormatter, wCharNullAndSingleChar)
  {
    // given
    auto& m_sf = getStringFormatter();
    const wchar_t* wnull = nullptr;
    // when
    m_sf.createLog(wnull, L" ", L'A');
    // then
    auto s = std::string(m_sf.getLog());
    EXPECT_NE(s.find("null"), std::string::npos);
    EXPECT_NE(s.find("A"), std::string::npos);
  }

  TEST_F(FStringFormatter, wideLongStringConversion)
  {
    // given
    auto& m_sf = getStringFormatter();
    std::wstring ws(400, L'Ж');
    // when
    m_sf.createLog(ws);
    // then
    auto s = std::string(m_sf.getLog());
    EXPECT_GT(s.size(), 400u);
  }

  TEST_F(FStringFormatter, appendSpaceManifold)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog("A");           // "A"
    m_sf.createLog("A", " ", "B"); // "A B"
    // then
    EXPECT_STREQ("A B", m_sf.getLog());
  }

  TEST_F(FStringFormatter, consecutiveLogsNoLeak)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog("first");
    auto s1 = std::string(m_sf.getLog());
    m_sf.createLog("second");
    auto s2 = std::string(m_sf.getLog());
    // then
    EXPECT_EQ("first", s1);
    EXPECT_EQ("second", s2);
  }

  TEST_F(FStringFormatter, pairNested)
  {
    // given
    auto& m_sf = getStringFormatter();
    std::pair<std::pair<int,int>, std::pair<int,int>> pp{{1,2},{3,4}};
    // when
    m_sf.createLog("PP: ", pp);
    // then
    auto s = std::string(m_sf.getLog());
    EXPECT_FALSE(s.empty());
  }

  TEST_F(FStringFormatter, stringViewAPI)
  {
    // given
    auto& m_sf = getStringFormatter();
    std::string_view sv = "hello_view";
    // when
    m_sf.createLog(sv);
    // then
    EXPECT_STREQ("hello_view", m_sf.getLog());
  }

  TEST_F(FStringFormatter, zeroAndMinusZeroDouble)
  {
    // given
    auto& m_sf = getStringFormatter();
    double pz = 0.0;
    double mz = -0.0;
    // when
    m_sf.createLog(pz, " ", mz);
    // then
    auto s = std::string(m_sf.getLog());
    EXPECT_FALSE(s.empty());
    EXPECT_STREQ("0 -0", s.c_str());
  }

  TEST_F(FStringFormatter, manyArgs)
  {
    // given
    auto& m_sf = getStringFormatter();
    // when
    m_sf.createLog("A", 1, "B", 2.5, "C", true, "D", nullptr);
    // then
    auto s = std::string(m_sf.getLog());
    EXPECT_NE(s.find("A1B"), std::string::npos);
    EXPECT_NE(s.find("2.5"), std::string::npos);
    EXPECT_NE(s.find("CtrueDnull"), std::string::npos);
  }

  TEST_F(FStringFormatter, threadLocalIndependenceBasic)
  {
    // given
    std::string r1, r2;
    // when
    std::thread t1([&]{ auto& f = getStringFormatter(); f.createLog("T1"); r1 = f.getLog(); });
    std::thread t2([&]{ auto& f = getStringFormatter(); f.createLog("T2"); r2 = f.getLog(); });
    t1.join();
    t2.join();
    // then
    EXPECT_EQ("T1", r1);
    EXPECT_EQ("T2", r2);
  }

}