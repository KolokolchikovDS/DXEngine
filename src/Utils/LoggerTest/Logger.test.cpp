#include <gtest\gtest.h>
import StringFormatter;

namespace loggerTest
{
  TEST(stringFormatter, string)
  {
    logger::CStringFormatter sf{};
    sf.createLogString("Str1");
    EXPECT_STREQ("Str1", sf.getLogStr());
  }
}
