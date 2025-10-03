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

    FQuatTest()
    {
    }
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

  TEST_F(FQuatTest, slerpEndpointsAndMid)
  {
    //given
    Quat a{0.0f, 0.0f, 0.0f};
    Quat b{0.0f, 90.0f, 0.0f};
    //when
    auto s0   = a.slerpSIMD(b, 0.0f);
    auto s1   = a.slerpSIMD(b, 1.0f);
    auto sMid = a.slerpSIMD(b, 0.5f);
    //then
    EXPECT_TRUE(s0.isNearEqual(a));
    EXPECT_TRUE(s1.isNearEqual(b));
    EXPECT_NEAR(sMid.dotSIMD(a), 0.9238795f, 1e-5f); // cos(22.5 deg)
  }

  TEST_F(FQuatTest, normalizeIdempotent)
  {
    //given
    auto qn = unormQuat.normalizeSIMD();
    //when
    auto qn2 = qn.normalizeSIMD();
    //then
    EXPECT_NEAR(qn.lengthSIMD(), 1.0f, 1e-6f);
    EXPECT_NEAR(qn2.lengthSIMD(), 1.0f, 1e-6f);
    EXPECT_NEAR(qn.x(), qn2.x(), 1e-6f);
    EXPECT_NEAR(qn.y(), qn2.y(), 1e-6f);
    EXPECT_NEAR(qn.z(), qn2.z(), 1e-6f);
    EXPECT_NEAR(qn.w(), qn2.w(), 1e-6f);
  }

  TEST_F(FQuatTest, inverseCompositionGivesIdentity)
  {
    //given
    auto qi = q2.getInverseSIMD();
    //when
    auto id1 = q2 * qi;
    auto id2 = qi * q2;
    //then
    EXPECT_NEAR(id1.x(), 0.0f, 1e-5f);
    EXPECT_NEAR(id1.y(), 0.0f, 1e-5f);
    EXPECT_NEAR(id1.z(), 0.0f, 1e-5f);
    EXPECT_NEAR(id1.w(), 1.0f, 1e-5f);
    EXPECT_NEAR(id2.x(), 0.0f, 1e-5f);
    EXPECT_NEAR(id2.y(), 0.0f, 1e-5f);
    EXPECT_NEAR(id2.z(), 0.0f, 1e-5f);
    EXPECT_NEAR(id2.w(), 1.0f, 1e-5f);
  }

  TEST_F(FQuatTest, dotWithNegatedIsMinusOne)
  {
    //given
    auto qn = q4.normalizeSIMD();
    Quat neg{-qn.x(), -qn.y(), -qn.z(), -qn.w()};
    //when
    auto d = qn.dotSIMD(neg);
    //then
    EXPECT_NEAR(d, -1.0f, 1e-5f);
  }

  TEST_F(FQuatTest, addAndSubInplaceMatchNonInplace)
  {
    //given
    auto a = q10;
    auto b = q11;
    //when
    auto add  = a + b;
    auto sub  = a - b;
    auto aAdd = a;
    aAdd += b;
    auto aSub = a;
    aSub -= b;
    //then
    EXPECT_NEAR(add.x(), aAdd.x(), 1e-6f);
    EXPECT_NEAR(add.y(), aAdd.y(), 1e-6f);
    EXPECT_NEAR(add.z(), aAdd.z(), 1e-6f);
    EXPECT_NEAR(add.w(), aAdd.w(), 1e-6f);
    EXPECT_NEAR(sub.x(), aSub.x(), 1e-6f);
    EXPECT_NEAR(sub.y(), aSub.y(), 1e-6f);
    EXPECT_NEAR(sub.z(), aSub.z(), 1e-6f);
    EXPECT_NEAR(sub.w(), aSub.w(), 1e-6f);
  }

  TEST_F(FQuatTest, multiplyAssociativitySanity)
  {
    //given
    auto a = q4;
    auto b = q10;
    auto c = q11;
    //when
    auto left  = (a * b) * c;
    auto right = a * (b * c);
    //then
    EXPECT_NEAR(left.x(), right.x(), 1e-5f);
    EXPECT_NEAR(left.y(), right.y(), 1e-5f);
    EXPECT_NEAR(left.z(), right.z(), 1e-5f);
    EXPECT_NEAR(left.w(), right.w(), 1e-5f);
  }

  TEST_F(FQuatTest, multiplyByIdentityNoChange)
  {
    //given
    Quat id{};
    auto a = q11;
    //when
    auto l = id * a;
    auto r = a * id;
    //then
    EXPECT_NEAR(l.x(), a.x(), 1e-6f);
    EXPECT_NEAR(l.y(), a.y(), 1e-6f);
    EXPECT_NEAR(l.z(), a.z(), 1e-6f);
    EXPECT_NEAR(l.w(), a.w(), 1e-6f);
    EXPECT_NEAR(r.x(), a.x(), 1e-6f);
    EXPECT_NEAR(r.y(), a.y(), 1e-6f);
    EXPECT_NEAR(r.z(), a.z(), 1e-6f);
    EXPECT_NEAR(r.w(), a.w(), 1e-6f);
  }

  TEST_F(FQuatTest, lengthInvarianceUnderNormalization)
  {
    //given
    auto a = unormQuat;
    //when
    auto ln  = a.lengthSIMD();
    auto an  = a.normalizeSIMD();
    auto lnn = an.lengthSIMD();
    //then
    EXPECT_GT(ln, 1.0f);
    EXPECT_NEAR(lnn, 1.0f, 1e-6f);
  }

  TEST_F(FQuatTest, slerpNearOppositeEndsStable)
  {
    //given
    Quat a{0.0f, 180.0f, 0.0f};
    Quat b{0.0f, -180.0f, 0.0f};
    //when
    auto sMid = a.slerpSIMD(b, 0.5f);
    //then
    EXPECT_NEAR(sMid.lengthSIMD(), 1.0f, 1e-4f);
  }

  TEST_F(FQuatTest, isNearEqualComponentWiseVsRotation)
  {
    //given
    auto qn = q4.normalizeSIMD();
    Quat neg{-qn.x(), -qn.y(), -qn.z(), -qn.w()};
    //when
    auto compNear = qn.isNearEqual(neg, 1e-4);
    auto d        = std::fabs(qn.dotSIMD(neg));
    //then
    EXPECT_FALSE(compNear);
    EXPECT_NEAR(d, 1.0f, 1e-5f);
  }

  TEST_F(FQuatTest, toStringContainsComponents)
  {
    //given
    auto s = q4.toString();
    //when
    auto hasX = s.find("X: ") != std::string::npos;
    auto hasY = s.find("Y: ") != std::string::npos;
    auto hasZ = s.find("Z: ") != std::string::npos;
    auto hasW = s.find("W: ") != std::string::npos;
    //then
    EXPECT_TRUE(hasX);
    EXPECT_TRUE(hasY);
    EXPECT_TRUE(hasZ);
    EXPECT_TRUE(hasW);
  }

  TEST_F(FQuatTest, multiplyThenInverseRestore)
  {
    //given
    auto a = q4;
    auto b = q10;
    //when
    auto c        = a * b;
    auto restored = c * (b.getInverseSIMD()) * (a.getInverseSIMD());
    //then
    EXPECT_NEAR(restored.x(), 0.0f, 1e-5f);
    EXPECT_NEAR(restored.y(), 0.0f, 1e-5f);
    EXPECT_NEAR(restored.z(), 0.0f, 1e-5f);
    EXPECT_NEAR(restored.w(), 1.0f, 1e-5f);
  }

  TEST_F(FQuatTest, chainingAssignment)
  {
    //given
    Quat a{}, b{}, c{};
    //when
    a = b = c = q11;
    //then
    EXPECT_FLOAT_EQ(a.x(), q11.x());
    EXPECT_FLOAT_EQ(a.y(), q11.y());
    EXPECT_FLOAT_EQ(a.z(), q11.z());
    EXPECT_FLOAT_EQ(a.w(), q11.w());
    EXPECT_FLOAT_EQ(b.x(), q11.x());
    EXPECT_FLOAT_EQ(b.y(), q11.y());
    EXPECT_FLOAT_EQ(b.z(), q11.z());
    EXPECT_FLOAT_EQ(b.w(), q11.w());
  }

  TEST_F(FQuatTest, multiplyNormalizationPreserved)
  {
    //given
    auto a = q4.normalizeSIMD();
    auto b = q10.normalizeSIMD();
    //when
    auto c   = a * b;
    auto len = c.lengthSIMD();
    //then
    EXPECT_NEAR(len, 1.0f, 1e-5f);
  }

  TEST_F(FQuatTest, slerpMonotonicDot)
  {
    //given
    auto a = q1;
    auto b = q4;
    //when
    auto s25 = a.slerpSIMD(b, 0.25f);
    auto s50 = a.slerpSIMD(b, 0.5f);
    auto s75 = a.slerpSIMD(b, 0.75f);
    //then
    EXPECT_LT(s25.dotSIMD(b), s50.dotSIMD(b));
    EXPECT_LT(s50.dotSIMD(b), s75.dotSIMD(b));
  }

  TEST_F(FQuatTest, nearEqualSmallAngleDifference)
  {
    //given
    Quat a{0.0f, 89.999f, 0.0f};
    Quat b{0.0f, 90.001f, 0.0f};
    //when
    auto near = a.isNearEqual(b, 1e-3);
    //then
    EXPECT_TRUE(near);
  }
}