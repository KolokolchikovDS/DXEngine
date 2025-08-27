#include <gtest\gtest.h>
import StringFormatter;

namespace loggerTest
{
  struct stringFormatter : public testing::Test
  {
    logger::CStringFormatter sf{};
  };

  TEST_F(stringFormatter, chars)
  {
    sf.createLogString("Str1");
    EXPECT_STREQ("Str1", sf.getLogStr());
  }

  TEST_F(stringFormatter, multChars)
  {
    sf.createLogString("Str ", "Str ", "Str");
    EXPECT_STREQ("Str Str Str", sf.getLogStr());
  }

  TEST_F(stringFormatter, string)
  {
    sf.createLogString(std::string{"Str"});
    EXPECT_STREQ("Str", sf.getLogStr());
  }

  TEST_F(stringFormatter, multString)
  {
    std::string st{"Str"};
    sf.createLogString(std::string{"Str"}, st);
    EXPECT_STREQ("StrStr", sf.getLogStr());
  }

  TEST_F(stringFormatter, intTest)
  {
    sf.createLogString(1000001);
    EXPECT_STREQ("1000001", sf.getLogStr());
  }

  TEST_F(stringFormatter, floatTest)
  {
    float f = 1.666660f;
    sf.createLogString(f);
    EXPECT_STREQ("1.666660", sf.getLogStr());
  }

  TEST_F(stringFormatter, doubleTest)
  {
    double d = 1.555550;
    sf.createLogString("d value is: ",d);
    EXPECT_STREQ("d value is: 1.555550", sf.getLogStr());
  }

  TEST_F(stringFormatter, boolTest)
  {
    sf.createLogString(true);
    EXPECT_STREQ(" TRUE ", sf.getLogStr());
  }

  TEST_F(stringFormatter, boolTest2)
  {
    bool res = false;
    sf.createLogString("res is:",res);
    EXPECT_STREQ("res is: FALSE ", sf.getLogStr());
  }

  TEST_F(stringFormatter, pointer)
  {
    int* p = nullptr;
    sf.createLogString(p);
    EXPECT_STREQ(" is nullptr ", sf.getLogStr());
  }

  TEST_F(stringFormatter, uniquePtrNull)
  {
    std::unique_ptr<int> p = nullptr;
    sf.createLogString("pointer: ", p.get());
    EXPECT_STREQ("pointer:  is nullptr ", sf.getLogStr());
  }
  
  TEST_F(stringFormatter, uniquePtrValid)
  {
    std::unique_ptr<int> upValid = std::make_unique<int>(1);
    sf.createLogString(upValid.get());
    EXPECT_STRNE(" is nullptr ", sf.getLogStr());
  }

  TEST_F(stringFormatter, wString)
  {
    std::wstring ws{L"ws"};
    sf.createLogString(ws);
    EXPECT_STREQ("ws", sf.getLogStr());
  }

  TEST_F(stringFormatter, wChar)
  {
    sf.createLogString(L"ws");
    EXPECT_STREQ("ws", sf.getLogStr());
  }

  TEST_F(stringFormatter, pair)
  {
    std::pair<int, int> pair{1, 2};
    sf.createLogString("Pair is - ",pair, ", is fault");
    EXPECT_STREQ("Pair is - Key: 1, Value: 2, is fault", sf.getLogStr());
  }

  
  
}