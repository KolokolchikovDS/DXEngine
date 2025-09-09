#include <gtest/gtest.h>

import <thread>;
import Engine.Foundation.StringUtils;
import Engine.Foundation.CoreTypes;
import <charconv>;

namespace stringUtilsTest
{
  struct FStringUtilsTest : public ::testing::Test
  {
  };

  TEST_F(FStringUtilsTest, intToString)
  {
    //given
    const auto res = utils::toString(123);
    //then
    EXPECT_STREQ(res.c_str(), "123");
  }

  TEST_F(FStringUtilsTest, intToWString)
  {
    //given
    const auto res = utils::toWString(123);
    //then
    EXPECT_STREQ(res.c_str(), L"123");
  }

  TEST_F(FStringUtilsTest, fToString)
  {
    //given
    const auto res = utils::toString(123.456f);
    //then
    EXPECT_STREQ(res.c_str(), "123.456");
  }

  TEST_F(FStringUtilsTest, fToWString)
  {
    //given
    const auto res = utils::toWString(123.456f);
    //then
    EXPECT_STREQ(res.c_str(), L"123.456");
  }

  TEST_F(FStringUtilsTest, dToString)
  {
    //given
    const auto res = utils::toString(123.45675555888, std::chars_format::general, 16);
    //then
    EXPECT_STREQ(res.c_str(), "123.45675555888");
  }

  TEST_F(FStringUtilsTest, dToWString)
  {
    //given
    const auto res = utils::toWString(123.4567555888, std::chars_format::general, 16);
    //then
    EXPECT_STREQ(res.c_str(), L"123.4567555888");
  }
}