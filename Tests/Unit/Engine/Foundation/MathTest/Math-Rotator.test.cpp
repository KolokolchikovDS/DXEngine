#include <gtest/gtest.h>

import Engine.Foundation.Math;

namespace mathTest
{
  struct FRotatorTest : public testing::Test
  {
    Rot r{};
    Rot r1{90.0f, 90.0f, 90.0f};
    Rot r2{90.0f, 90.0f, 90.0f};
    Rot r3{180.0f, 180.0f, 180.0f};
    Rot r4{180.00001f, 180.00001f, 180.00001f};
    RotD r5{-365.99995, -770.0005555, 3655.0};
  };

  TEST_F(FRotatorTest, standartMembers)
  {
    Rot r2(r1);
    EXPECT_NEAR(r2.pitch(), 90.0f, 0.0001f);
    EXPECT_NEAR(r2.yaw(), 90.0f, 0.0001f);
    EXPECT_NEAR(r2.roll(), 90.0f, 0.0001f);

    r2 = r;
    EXPECT_NEAR(r2.pitch(), 0.0f, 0.0001f);
    EXPECT_NEAR(r2.yaw(), 0.0f, 0.0001f);
    EXPECT_NEAR(r2.roll(), 0.0f, 0.0001f);

    Rot r3 = r2;
    EXPECT_NEAR(r3.pitch(), 0.0f, 0.0001f);
    EXPECT_NEAR(r3.yaw(), 0.0f, 0.0001f);
    EXPECT_NEAR(r3.roll(), 0.0f, 0.0001f);
  }

  TEST_F(FRotatorTest, getters)
  {
    Rot rt{};
    EXPECT_NEAR(rt.pitch(), 0.0f, 0.0001f);
    EXPECT_NEAR(rt.yaw(), 0.0f, 0.0001f);
    EXPECT_NEAR(rt.roll(), 0.0f, 0.0001f);
  }

  TEST_F(FRotatorTest, compareOperators)
  {
    auto res = (r1 == r2);
    EXPECT_TRUE(res);

    auto res2 = (r2 == r3);
    EXPECT_FALSE(res2);
  }

  TEST_F(FRotatorTest, add)
  {
    auto res = r3 + r2;
    EXPECT_FLOAT_EQ(res.pitch(), 270.0f);
    EXPECT_FLOAT_EQ(res.yaw(), 270.0f);
    EXPECT_FLOAT_EQ(res.roll(), 270.0f);

    r3 += r2;
    EXPECT_FLOAT_EQ(r3.pitch(), 270.0f);
    EXPECT_FLOAT_EQ(r3.yaw(), 270.0f);
    EXPECT_FLOAT_EQ(r3.roll(), 270.0f);
  }

  TEST_F(FRotatorTest, substract)
  {
    auto res = r3 - r2;
    EXPECT_FLOAT_EQ(res.pitch(), 90.0f);
    EXPECT_FLOAT_EQ(res.yaw(), 90.0f);
    EXPECT_FLOAT_EQ(res.roll(), 90.0f);

    r3 -= r2;
    EXPECT_FLOAT_EQ(r3.pitch(), 90.0f);
    EXPECT_FLOAT_EQ(r3.yaw(), 90.0f);
    EXPECT_FLOAT_EQ(r3.roll(), 90.0f);
  }

  TEST_F(FRotatorTest, scale)
  {
    auto res = r3 * 0.1f;
    EXPECT_FLOAT_EQ(res.pitch(), 18.0f);
    EXPECT_FLOAT_EQ(res.yaw(), 18.0f);
    EXPECT_FLOAT_EQ(res.roll(), 18.0f);

    r3 *= 0.5f;
    EXPECT_FLOAT_EQ(r3.pitch(), 90.0f);
    EXPECT_FLOAT_EQ(r3.yaw(), 90.0f);
    EXPECT_FLOAT_EQ(r3.roll(), 90.0f);

    auto res1 = r2 / 2.0f;
    EXPECT_FLOAT_EQ(res1.pitch(), 45.0f);
    EXPECT_FLOAT_EQ(res1.yaw(), 45.0f);
    EXPECT_FLOAT_EQ(res1.roll(), 45.0f);

    r2 /= 2.0f;
    EXPECT_FLOAT_EQ(r2.pitch(), 45.0f);
    EXPECT_FLOAT_EQ(r2.yaw(), 45.0f);
    EXPECT_FLOAT_EQ(r2.roll(), 45.0f);
  }

  TEST_F(FRotatorTest, isNearEqual)
  {
    auto res = (r3 == r4);
    EXPECT_FALSE(res);

    auto res1 = r3.isNearEqual(r4);
    EXPECT_TRUE(res1);
  }

  TEST_F(FRotatorTest, normalizeAngle360)
  {
    auto res = math::normalizeAngle360(90.0f);
    EXPECT_FLOAT_EQ(res, 90.0f);

    auto res1 = math::normalizeAngle360(0.0f);
    EXPECT_FLOAT_EQ(res1, 0);

    auto res2 = math::normalizeAngle360(180.0f);
    EXPECT_FLOAT_EQ(res2, 180.0f);

    auto res3 = math::normalizeAngle360(190.0f);
    EXPECT_FLOAT_EQ(res3, 190.0f);

    auto res4 = math::normalizeAngle360(350.0f);
    EXPECT_FLOAT_EQ(res4, 350.0f);

    auto res5 = math::normalizeAngle360(370.0f);
    EXPECT_FLOAT_EQ(res5, 10.0f);

    auto res6 = math::normalizeAngle360(730.0f);
    EXPECT_FLOAT_EQ(res6, 10.0f);

    auto res7 = math::normalizeAngle360(-540.0f);
    EXPECT_FLOAT_EQ(res7, 180.0f);

    auto res8 = math::normalizeAngle360(-0.0f);
    EXPECT_FLOAT_EQ(res8, 0.0f);
  }

  TEST_F(FRotatorTest, normalizeRotator360)
  {
    auto res = r1.normalize360();
    EXPECT_FLOAT_EQ(res.pitch(), 90.0f);
    EXPECT_FLOAT_EQ(res.yaw(), 90.0f);
    EXPECT_FLOAT_EQ(res.roll(), 90.0f);

    auto res1 = r5.normalize360();
    EXPECT_DOUBLE_EQ(res1.pitch(), 354.00005);
    EXPECT_DOUBLE_EQ(res1.yaw(), 309.9994445);
    EXPECT_DOUBLE_EQ(res1.roll(), 55.0);
  }
}