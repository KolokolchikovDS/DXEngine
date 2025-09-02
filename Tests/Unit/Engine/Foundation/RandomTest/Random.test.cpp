#include <gtest/gtest.h>
import Engine.Foundation.Random;


namespace randTest
{
  struct FRandomTest : public ::testing::Test
  {
  };

  TEST_F(FRandomTest, randNormal)
  {
    //when
    auto res = getRandInt(1, 10);
    //then
    EXPECT_GE(res, 1);
    EXPECT_LE(res, 10);
  }

  TEST_F(FRandomTest, randFloat)
  {
    //when
    auto res = getRandFloat(0.0f, 1.0f);
    //then
    EXPECT_GE(res, 0.0f);
    EXPECT_LE(res, 1.0f);
  }

  TEST_F(FRandomTest, randDouble)
  {
    //when
    auto res = getRandDouble(0.0, 1.0);
    //then
    EXPECT_GE(res, 0.0);
    EXPECT_LE(res, 1.0);
  }

  TEST_F(FRandomTest, setSeed)
  {
    //given
    setSeed(1);
    //when
    auto res1 = getRandInt(1, 10);
    auto res2 = getRandInt(1, 10);
    auto res3 = getRandInt(1, 10);
    //then
    EXPECT_EQ(res1, 5);
    EXPECT_EQ(res2, 10);
    EXPECT_EQ(res3, 8);
  }
}