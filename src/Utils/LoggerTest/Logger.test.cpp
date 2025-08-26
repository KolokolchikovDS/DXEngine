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
    sf.createLogString(d);
    EXPECT_STREQ("1.555550", sf.getLogStr());
  }

  TEST_F(stringFormatter, boolTest)
  {
    sf.createLogString(true);
    EXPECT_STREQ(" TRUE ", sf.getLogStr());
  }

  TEST_F(stringFormatter, boolTest2)
  {
    bool res = false;
    sf.createLogString(res);
    EXPECT_STREQ(" FALSE ", sf.getLogStr());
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
    sf.createLogString(p);
    EXPECT_STREQ(" NULLPTR ", sf.getLogStr());
  }
  
  TEST_F(stringFormatter, uniquePtrValid)
  {
    std::unique_ptr<int> upValid = std::make_unique<int>(1);
    sf.createLogString(upValid);
    EXPECT_STREQ(" NULLPTR ", sf.getLogStr());
  }

  
}