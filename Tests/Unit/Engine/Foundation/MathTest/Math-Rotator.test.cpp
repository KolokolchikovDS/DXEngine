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
    Rot r22(r1);
    EXPECT_NEAR(r22.pitch(), 90.0f, 0.0001f);
    EXPECT_NEAR(r22.yaw(), 90.0f, 0.0001f);
    EXPECT_NEAR(r22.roll(), 90.0f, 0.0001f);

    r22 = r;
    EXPECT_NEAR(r22.pitch(), 0.0f, 0.0001f);
    EXPECT_NEAR(r22.yaw(), 0.0f, 0.0001f);
    EXPECT_NEAR(r22.roll(), 0.0f, 0.0001f);

    Rot r33 = r22;
    EXPECT_NEAR(r33.pitch(), 0.0f, 0.0001f);
    EXPECT_NEAR(r33.yaw(), 0.0f, 0.0001f);
    EXPECT_NEAR(r33.roll(), 0.0f, 0.0001f);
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

  TEST_F(FRotatorTest, normalizeAngle180_Basic)
{
  // given
  // when
  auto a0   = math::normalizeAngle180(0.0f);
  auto a90  = math::normalizeAngle180(90.0f);
  auto a180 = math::normalizeAngle180(180.0f);
  auto aNeg180 = math::normalizeAngle180(-180.0f);
  // then
  EXPECT_FLOAT_EQ(a0, 0.0f);
  EXPECT_FLOAT_EQ(a90, 90.0f);
  EXPECT_FLOAT_EQ(a180, -180.0f);
  EXPECT_FLOAT_EQ(aNeg180, -180.0f);
}

TEST_F(FRotatorTest, normalizeAngle180_WrapAround)
{
  // when
  auto a181  = math::normalizeAngle180(181.0f);
  auto a179  = math::normalizeAngle180(179.0f);
  auto aM181 = math::normalizeAngle180(-181.0f);
  auto aM179 = math::normalizeAngle180(-179.0f);
  // then
  EXPECT_FLOAT_EQ(a181, -179.0f);
  EXPECT_FLOAT_EQ(a179, 179.0f);
  EXPECT_FLOAT_EQ(aM181, 179.0f);
  EXPECT_FLOAT_EQ(aM179, -179.0f);
}

TEST_F(FRotatorTest, normalizeAngle180_LargeMagnitudes)
{
  // when
  auto a1 = math::normalizeAngle180(540.0f);
  auto a2 = math::normalizeAngle180(-540.0f);
  auto a3 = math::normalizeAngle180(720.0f + 225.0f);
  // then
  EXPECT_FLOAT_EQ(a1, -180.0f);
  EXPECT_FLOAT_EQ(a2, -180.0f);
  EXPECT_FLOAT_EQ(a3, -135.0f);
}

TEST_F(FRotatorTest, normalizeAngle180_DoublePrecision)
{
  // when
  auto d1 = math::normalizeAngle180(365.0000000001);
  auto d2 = math::normalizeAngle180(-365.0000000001);
  // then
  EXPECT_NEAR(d1, 5.0000000001, 1e-10);
  EXPECT_NEAR(d2, -5.0000000001, 1e-10);
}

TEST_F(FRotatorTest, normalizeRotator180_AllComponents)
{
  // given
  Rot rA{270.0f, -270.0f, 540.0f};
  // when
  Rot rN{ math::normalizeAngle180(rA.pitch()),
          math::normalizeAngle180(rA.yaw()),
          math::normalizeAngle180(rA.roll()) };
  // then
  EXPECT_FLOAT_EQ(rN.pitch(), -90.0f);
  EXPECT_FLOAT_EQ(rN.yaw(), 90.0f);
  EXPECT_FLOAT_EQ(rN.roll(), -180.0f);
}

TEST_F(FRotatorTest, isNearEqual_DifferentPrecisions)
{
  // given
  Rot  rfA{10.0001f, -20.0001f, 30.0001f};
  Rot  rfB{10.0002f, -20.0002f, 30.0002f};
  RotD rdA{10.00000001, -20.00000001, 30.00000001};
  RotD rdB{10.00000002, -20.00000002, 30.00000002};
  // when
  bool fNear = rfA.isNearEqual(rfB, 0.001f);
  bool dNear = rdA.isNearEqual(rdB, 1e-6f);
  // then
  EXPECT_TRUE(fNear);
  EXPECT_TRUE(dNear);
}

TEST_F(FRotatorTest, arithmeticAssociativitySanity)
{
  // given
  Rot a{10.0f, 20.0f, 30.0f};
  Rot b{5.0f, 15.0f, -10.0f};
  Rot c{-2.0f, 3.0f, 4.0f};
  // when
  auto left = (a + b) + c;
  auto right = a + (b + c);
  // then
  EXPECT_NEAR(left.pitch(), right.pitch(), 1e-6f);
  EXPECT_NEAR(left.yaw(), right.yaw(), 1e-6f);
  EXPECT_NEAR(left.roll(), right.roll(), 1e-6f);
}

TEST_F(FRotatorTest, scaleThenDivideIdentity)
{
  // given
  Rot a{12.5f, -37.5f, 90.0f};
  // when
  auto s = a * 3.5f;
  auto d = s / 3.5f;
  // then
  EXPECT_NEAR(d.pitch(), a.pitch(), 1e-6f);
  EXPECT_NEAR(d.yaw(), a.yaw(), 1e-6f);
  EXPECT_NEAR(d.roll(), a.roll(), 1e-6f);
}

TEST_F(FRotatorTest, inplaceOpsMatchNonInplace)
{
  // given
  Rot a{15.0f, -45.0f, 120.0f};
  Rot b{5.0f, 10.0f, -20.0f};
  // when
  auto sum = a + b;
  auto diff = a - b;
  Rot a1 = a; a1 += b;
  Rot a2 = a; a2 -= b;
  // then
  EXPECT_NEAR(sum.pitch(), a1.pitch(), 1e-6f);
  EXPECT_NEAR(sum.yaw(),   a1.yaw(),   1e-6f);
  EXPECT_NEAR(sum.roll(),  a1.roll(),  1e-6f);
  EXPECT_NEAR(diff.pitch(), a2.pitch(), 1e-6f);
  EXPECT_NEAR(diff.yaw(),   a2.yaw(),   1e-6f);
  EXPECT_NEAR(diff.roll(),  a2.roll(),  1e-6f);
}

TEST_F(FRotatorTest, toStringFormat)
{
  // given
  Rot a{12.0f, 34.5f, -6.25f};
  // when
  auto s = a.toString();
  // then
  EXPECT_NE(s.find("Pitch:"), std::string::npos);
  EXPECT_NE(s.find("Yaw:"), std::string::npos);
  EXPECT_NE(s.find("Roll:"), std::string::npos);
}

TEST_F(FRotatorTest, zeroDefaultInitialization)
{
  // when
  Rot a{};
  // then
  EXPECT_FLOAT_EQ(a.pitch(), 0.0f);
  EXPECT_FLOAT_EQ(a.yaw(), 0.0f);
  EXPECT_FLOAT_EQ(a.roll(), 0.0f);
}

TEST_F(FRotatorTest, copyMoveAssignment)
{
  // given
  Rot a{1.0f, 2.0f, 3.0f};
  // when
  Rot b = a;
  Rot c{0.0f, 0.0f, 0.0f};
  c = a;
  Rot d{std::move(a)};
  Rot e{0.0f, 0.0f, 0.0f};
  e = std::move(b);
  // then
  EXPECT_FLOAT_EQ(c.pitch(), 1.0f);
  EXPECT_FLOAT_EQ(c.yaw(), 2.0f);
  EXPECT_FLOAT_EQ(c.roll(), 3.0f);
  EXPECT_FLOAT_EQ(d.pitch(), 1.0f);
  EXPECT_FLOAT_EQ(d.yaw(), 2.0f);
  EXPECT_FLOAT_EQ(d.roll(), 3.0f);
  EXPECT_FLOAT_EQ(e.pitch(), 1.0f);
  EXPECT_FLOAT_EQ(e.yaw(), 2.0f);
  EXPECT_FLOAT_EQ(e.roll(), 3.0f);
}
}