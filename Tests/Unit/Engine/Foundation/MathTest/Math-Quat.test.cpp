#include <gtest/gtest.h>

import Engine.Foundation.Math;

namespace mathTest
{
  struct FQuatTest : public testing::Test
  {
    Quat q{};
    Quat q1{0.0f, 0.0f, 0.0f};
    Quat q2{90.0f, 90.0f, 90.0f};
    Rot rot{90.0f, 90.0f, 90.0f};
    Quat q3{-90.0f, -90.0f, -90.0f};
    Quat q4{0.0f, 90.0f, 0.0f};
    Quat q5{0.0f, -90.0f, 0.0f};
    Quat q6{0.0f, 180.0f, 0.0f};
    Quat q7{0.0f, -180.0f, 0.0f};
    Quat q8{0.0f, 91.0f, 0.0f};
    Quat q9{0.0f, 90.1f, 0.0f};
    Quat q10{90.0f, 0.0f, 0.0f};
    Quat q11{90.0f, 90.0f, 0.0f};
    Quat q12{90.0000001f, 89.9999999f, 0.0f};

    Quat unormQuat{1.355987f, 5.1554f, -3.24588f, 2.5899f};

    FQuatTest() {}
  };

  TEST_F(FQuatTest, init)
  {
    auto res = (q == q1);
    EXPECT_TRUE(res);
  }

  TEST_F(FQuatTest, standartMembers)
  {
    Quat qt{rot};
    auto res1 = (qt == q2);
    EXPECT_TRUE(res1);

    q = q1 = q2;
    EXPECT_FLOAT_EQ(q.x(), q1.x());
    EXPECT_FLOAT_EQ(q.y(), q1.y());
    EXPECT_FLOAT_EQ(q.z(), q1.z());
    EXPECT_FLOAT_EQ(q.w(), q1.w());
    EXPECT_FLOAT_EQ(q.x(), q2.x());
    EXPECT_FLOAT_EQ(q.y(), q2.y());
    EXPECT_FLOAT_EQ(q.z(), q2.z());
    EXPECT_FLOAT_EQ(q.w(), q2.w());
  }

  TEST_F(FQuatTest, dot)
  {
    auto res1 = q4.dotSIMD(q8);
    EXPECT_FLOAT_EQ(res1, 0.99996185f);

    auto res2 = q4.dotSIMD(q9);
    EXPECT_FLOAT_EQ(res2, 0.99999952f);

    auto res3 = q1.dotSIMD(q4);
    EXPECT_FLOAT_EQ(res3, 0.70710671f);
  }

  TEST_F(FQuatTest, inverse)
  {
    auto res  = q2.getInverseSIMD();
    auto res1 = res.getInverseSIMD();
    EXPECT_FLOAT_EQ(res1.x(), q2.x());
    EXPECT_FLOAT_EQ(res1.y(), q2.y());
    EXPECT_FLOAT_EQ(res1.z(), q2.z());
    EXPECT_FLOAT_EQ(res1.w(), q2.w());
  }

  TEST_F(FQuatTest, normalize)
  {
    auto res = q2.lengthSIMD();
    EXPECT_FLOAT_EQ(res, 1.0f);

    auto res1 = unormQuat.lengthSIMD();
    EXPECT_FLOAT_EQ(res1, 6.7572303f);

    auto quat = unormQuat.normalizeSIMD();
    auto res2 = quat.lengthSIMD();
    EXPECT_FLOAT_EQ(res2, 1.0f);
  }

  TEST_F(FQuatTest, multiply)
  {
    auto res1 = q4 * q5;
    EXPECT_FLOAT_EQ(res1.x(), 0.0);
    EXPECT_FLOAT_EQ(res1.y(), 0.0);
    EXPECT_FLOAT_EQ(res1.z(), 0.0);
    EXPECT_FLOAT_EQ(res1.w(), 1.0);
    q4 *= q5;
    EXPECT_FLOAT_EQ(res1.x(), q4.x());
    EXPECT_FLOAT_EQ(res1.y(), q4.y());
    EXPECT_FLOAT_EQ(res1.z(), q4.z());
    EXPECT_FLOAT_EQ(res1.w(), q4.w());
  }

  TEST_F(FQuatTest, substract)
  {
    auto res = q2 - q3;
    EXPECT_NEAR(res.x(), 0.707106, 0.00001);
    EXPECT_NEAR(res.y(), 0.707106, 0.00001);
    EXPECT_NEAR(res.z(), 0.707106, 0.00001);
    EXPECT_NEAR(res.w(), 0.707106, 0.00001);
  }

  TEST_F(FQuatTest, add)
  {
    auto res = q2 + q3;
    EXPECT_NEAR(res.x(), 0.707106, 0.00001);
    EXPECT_NEAR(res.y(), -0.707106, 0.00001);
    EXPECT_NEAR(res.z(), -0.707106, 0.00001);
    EXPECT_NEAR(res.w(), 0.707106, 0.00001);
  }

  TEST_F(FQuatTest, compare)
  {
    EXPECT_TRUE(q8 != q9);
    EXPECT_TRUE(q2 == Quat{rot});
    EXPECT_TRUE(q11.isNearEqual(q12));
  }

  TEST_F(FQuatTest, length)
  {
    EXPECT_NEAR(q1.lengthSqSIMD(), 1, 0.00001);
    EXPECT_NEAR(q1.lengthSIMD(), 1, 0.00001);

    auto res1 = q4 * q5;
    EXPECT_NEAR(res1.lengthSIMD(), 1, 0.00001);
  }
}