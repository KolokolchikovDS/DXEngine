#include <gtest/gtest.h>

import Engine.Foundation.Math;

namespace mathTest
{
  struct FVectorTest : public testing::Test
  {
    Vec2I v2iA{1, 1};
    Vec2I v2iB{2, -3};
    Vec2I v2iC{0, 0};

    Vec3 v3A{1.0f, 2.0f, 3.0f};
    Vec3 v3B{-1.0f, -2.0f, -3.0f};

    Vec3D v3C{0.0, 1.0, 0.0};
    Vec3D v3D{0.0, -1.0, 0.0};

    Vec3 fv{0.0f, 0.0f, 1.0f};
    Vec3 rv{1.0f, 0.0f, 0.0f};
    Vec3 uv{0.0f, 1.0f, 0.0f};
    Vec3 bv1{0.0f, 0.0f, -1.0f};
    Vec3 bv{0.0f, 0.5f, -0.5f};


    Vec4D v4A{1.0, 1.0, 0.0, 0.0};
    Vec4D v4B{0.0, 1.0, 1.0, 0.0};
    Vec4D v4C{0.1, 0.1, 0.1, 0.0};
    Vec4D v4D{0.0, 0.0, 0.0, 0.0};

    Vec4D v4E{0.200000001, 0.2, 0.2, 0.0};
    Vec4D v4F{0.2, 0.2, 0.2, 0.0};

    Vec4D vec{15.0, 25.0, 35.0, 0};
    Vec4D vec1{155.0, 255.0, 355.0, 0};

    Vec4D vec4one{1.0, 1.0, 1.0, 1.0};

    Vec3 l1{100.0f, 100.0f, 100.0f};
    Vec3 l2{-100.0f, -100.0f, -100.0f};

    Vec3I v3i{2, 1, 3};

    FVectorTest()
    {
    }
  };

  TEST_F(FVectorTest, getters)
  {
    EXPECT_FLOAT_EQ(v3A.x(), 1.0f);
    EXPECT_FLOAT_EQ(v3A.y(), 2.0f);
    EXPECT_FLOAT_EQ(v3A.z(), 3.0f);

    v3A.x() += 10.0f;
    EXPECT_FLOAT_EQ(v3A.x(), 11.0f);

    v3A.y() *= 2.0f;
    EXPECT_FLOAT_EQ(v3A.y(), 4.0f);

    v3A.z() -= 10.0f;
    EXPECT_FLOAT_EQ(v3A.z(), -7.0f);
  }

  TEST_F(FVectorTest, dot)
  {
    auto res = v3C.dot(v3D);
    EXPECT_DOUBLE_EQ(res, -1.0);

    auto res2 = v3A.dot(v3B);
    EXPECT_FLOAT_EQ(res2, -14.0f);

    auto res3 = v2iA.dot(v2iB);
    EXPECT_EQ(res3, -1);

    auto res4 = v3C.dotSIMD(v3D);
    EXPECT_DOUBLE_EQ(res, res4);

    auto res5 = v3A.dotSIMD(v3B);
    EXPECT_DOUBLE_EQ(res2, res5);
  }

  TEST_F(FVectorTest, toSting)
  {
    auto res = v3A.toString();
    EXPECT_STREQ(res.c_str(), "X: 1.000000 Y: 2.000000 Z: 3.000000");
  }

  TEST_F(FVectorTest, cross)
  {
    auto res = fv.cross(rv);
    EXPECT_FLOAT_EQ(res.x(), 0.0f);
    EXPECT_FLOAT_EQ(res.y(), 1.0f);
    EXPECT_FLOAT_EQ(res.z(), 0.0f);

    auto res2 = rv.cross(fv);
    EXPECT_FLOAT_EQ(res2.x(), 0.0f);
    EXPECT_FLOAT_EQ(res2.y(), -1.0f);
    EXPECT_FLOAT_EQ(res2.z(), 0.0f);

    auto res3 = v3A.cross(v3B);
    EXPECT_FLOAT_EQ(res3.x(), 0.0f);
    EXPECT_FLOAT_EQ(res3.y(), 0.0f);
    EXPECT_FLOAT_EQ(res3.z(), 0.0f);

    auto res4 = v4A.cross(v4B);
    EXPECT_DOUBLE_EQ(res4.x(), 1.0);
    EXPECT_DOUBLE_EQ(res4.y(), -1.0);
    EXPECT_DOUBLE_EQ(res4.z(), 1.0);
  }

  TEST_F(FVectorTest, copyCtor)
  {
    Vec2I res(v2iA);
    EXPECT_EQ(res.x(), 1);
    EXPECT_EQ(res.y(), 1);

    Vec3 res1(v3A);
    EXPECT_FLOAT_EQ(res1.x(), 1.0f);
    EXPECT_FLOAT_EQ(res1.y(), 2.0f);
    EXPECT_FLOAT_EQ(res1.z(), 3.0f);
  }

  TEST_F(FVectorTest, assignOperator)
  {
    Vec2I res{};
    res = v2iA;
    EXPECT_EQ(res.x(), 1);
    EXPECT_EQ(res.y(), 1);

    Vec3 res1{};
    res1 = v3A;
    EXPECT_FLOAT_EQ(res1.x(), 1.0f);
    EXPECT_FLOAT_EQ(res1.y(), 2.0f);
    EXPECT_FLOAT_EQ(res1.z(), 3.0f);

    Vec2I res2{};
    res2 = res2;
    EXPECT_EQ(res2.x(), 0);
    EXPECT_EQ(res2.y(), 0);

    v3A = v3B = fv = rv;
    EXPECT_FLOAT_EQ(v3A.x(), 1.0f);
    EXPECT_FLOAT_EQ(v3A.y(), 0.0f);
    EXPECT_FLOAT_EQ(v3A.z(), 0.0f);

    EXPECT_FLOAT_EQ(v3B.x(), 1.0f);
    EXPECT_FLOAT_EQ(v3B.y(), 0.0f);
    EXPECT_FLOAT_EQ(v3B.z(), 0.0f);

    EXPECT_FLOAT_EQ(fv.x(), 1.0f);
    EXPECT_FLOAT_EQ(fv.y(), 0.0f);
    EXPECT_FLOAT_EQ(fv.z(), 0.0f);

    EXPECT_FLOAT_EQ(rv.x(), 1.0f);
    EXPECT_FLOAT_EQ(rv.y(), 0.0f);
    EXPECT_FLOAT_EQ(rv.z(), 0.0f);
  }

  TEST_F(FVectorTest, compareOperator)
  {
    bool res = (v2iA == v2iB);
    EXPECT_FALSE(res);

    v2iA      = v2iB;
    bool res1 = (v2iA == v2iB);
    EXPECT_TRUE(res1);

    bool res3 = (v4A == v4B);
    EXPECT_FALSE(res3);

    v4A       = v4B;
    bool res4 = (v4A == v4B);
    EXPECT_TRUE(res4);

    bool res5 = (v3C != v3D);
    EXPECT_TRUE(res5);
  }

  TEST_F(FVectorTest, add)
  {
    auto res = v2iA + v2iB;
    EXPECT_EQ(res.x(), 3);
    EXPECT_EQ(res.y(), -2);

    auto res1 = v3A + v3B;
    EXPECT_FLOAT_EQ(res1.x(), 0.0f);
    EXPECT_FLOAT_EQ(res1.y(), 0.0f);
    EXPECT_FLOAT_EQ(res1.z(), 0.0f);

    v4A += v4B;
    EXPECT_DOUBLE_EQ(v4A.x(), 1.0);
    EXPECT_DOUBLE_EQ(v4A.y(), 2.0);
    EXPECT_DOUBLE_EQ(v4A.z(), 1.0);
    EXPECT_DOUBLE_EQ(v4A.w(), 0.0);
  }

  TEST_F(FVectorTest, substraction)
  {
    auto res = v3A - v3B;
    EXPECT_FLOAT_EQ(res.x(), 2.0f);
    EXPECT_FLOAT_EQ(res.y(), 4.0f);
    EXPECT_FLOAT_EQ(res.z(), 6.0f);

    v4A -= v4B;
    EXPECT_DOUBLE_EQ(v4A.x(), 1.0);
    EXPECT_DOUBLE_EQ(v4A.y(), 0.0);
    EXPECT_DOUBLE_EQ(v4A.z(), -1.0);
    EXPECT_DOUBLE_EQ(v4A.w(), 0.0);
  }

  TEST_F(FVectorTest, vectorsDivision)
  {
    auto res = v3A * v3B;
    EXPECT_FLOAT_EQ(res.x(), -1.0f);
    EXPECT_FLOAT_EQ(res.y(), -4.0f);
    EXPECT_FLOAT_EQ(res.z(), -9.0f);

    v4A *= v4B;
    EXPECT_DOUBLE_EQ(v4A.x(), 0.0);
    EXPECT_DOUBLE_EQ(v4A.y(), 1.0);
    EXPECT_DOUBLE_EQ(v4A.z(), 0.0);
    EXPECT_DOUBLE_EQ(v4A.w(), 0.0);
  }

  TEST_F(FVectorTest, vectorsSubDivision)
  {
    auto res = v3A / v3B;
    EXPECT_FLOAT_EQ(res.x(), -1.0f);
    EXPECT_FLOAT_EQ(res.y(), -1.0f);
    EXPECT_FLOAT_EQ(res.z(), -1.0f);

    auto res1 = v2iA / v2iB;
    EXPECT_EQ(res1.x(), 0);
    EXPECT_EQ(res1.y(), 0);

    auto res2 = v2iB / v2iA;
    EXPECT_EQ(res2.x(), 2);
    EXPECT_EQ(res2.y(), -3);

    v3A /= v3B;
    EXPECT_DOUBLE_EQ(v3A.x(), -1.0);
    EXPECT_DOUBLE_EQ(v3A.y(), -1.0);
    EXPECT_DOUBLE_EQ(v3A.z(), -1.0);
  }

  TEST_F(FVectorTest, lengthSq)
  {
    auto res = v3A.lengthSq();
    EXPECT_FLOAT_EQ(res, 14.0f);

    auto res1 = v4A.lengthSq();
    EXPECT_DOUBLE_EQ(res1, 2.0);
  }

  TEST_F(FVectorTest, length)
  {
    auto res = v3A.length();
    EXPECT_FLOAT_EQ(res, 3.741657386f);

    auto res1 = v4A.length();
    EXPECT_DOUBLE_EQ(res1, 1.414213562373095);

    auto res2 = v2iB.length();
    EXPECT_EQ(res2, 3.605551275463989);
  }

  TEST_F(FVectorTest, normalize)
  {
    auto res = v3A.normalize();
    EXPECT_FLOAT_EQ(res.length(), 1.0f);

    auto res1 = v2iA.normalize();
    EXPECT_DOUBLE_EQ(res1.length(), 1.0);

    auto res2 = v4A.normalize();
    EXPECT_DOUBLE_EQ(res2.length(), 1.0);

    auto res3 = v4B.normalize();
    EXPECT_DOUBLE_EQ(res3.length(), 1.0);

    auto res4 = v4C.normalize();
    EXPECT_DOUBLE_EQ(res4.length(), 1.0);

    auto res0 = v3A.normalizeSIMD();
    EXPECT_DOUBLE_EQ(res.x(), res0.x());
    EXPECT_DOUBLE_EQ(res.y(), res0.y());
    EXPECT_DOUBLE_EQ(res.z(), res0.z());
  }

  TEST_F(FVectorTest, isNearlyEqual)
  {
    auto res = (v4E == v4F);
    EXPECT_FALSE(res);

    auto res1 = v4E.isNearEqual(v4F);
    EXPECT_TRUE(res1);
  }

  TEST_F(FVectorTest, scaleOperators)
  {
    auto res = v3A * 2.0f;
    EXPECT_FLOAT_EQ(res.x(), 2.0f);
    EXPECT_FLOAT_EQ(res.y(), 4.0f);
    EXPECT_FLOAT_EQ(res.z(), 6.0f);

    auto res1 = v3A / 2.0f;
    EXPECT_FLOAT_EQ(res1.x(), 0.5f);
    EXPECT_FLOAT_EQ(res1.y(), 1.0f);
    EXPECT_FLOAT_EQ(res1.z(), 1.5f);

    auto res2 = v4F * 0.5;
    EXPECT_DOUBLE_EQ(res2.x(), 0.1);
    EXPECT_DOUBLE_EQ(res2.y(), 0.1);
    EXPECT_DOUBLE_EQ(res2.z(), 0.1);
    EXPECT_DOUBLE_EQ(res2.w(), 0);

    v3A *= 3.0f;
    EXPECT_FLOAT_EQ(v3A.x(), 3.0f);
    EXPECT_FLOAT_EQ(v3A.y(), 6.0f);
    EXPECT_FLOAT_EQ(v3A.z(), 9.0f);

    v3A /= 3.0f;
    EXPECT_FLOAT_EQ(v3A.x(), 1.0f);
    EXPECT_FLOAT_EQ(v3A.y(), 2.0f);
    EXPECT_FLOAT_EQ(v3A.z(), 3.0f);

    auto res3 = v2iA / 2;
    EXPECT_DOUBLE_EQ(res3.x(), 0.5);
    EXPECT_DOUBLE_EQ(res3.y(), 0.5);
  }

  TEST_F(FVectorTest, statics)
  {
    auto res = Vec3::zero();
    EXPECT_FLOAT_EQ(res.x(), 0.0f);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);
    EXPECT_FLOAT_EQ(res.z(), 0.0f);

    auto res1 = Vec4::one();
    EXPECT_FLOAT_EQ(res1.x(), 1.0f);
    EXPECT_FLOAT_EQ(res1.y(), 1.0f);
    EXPECT_FLOAT_EQ(res1.z(), 1.0f);
    EXPECT_FLOAT_EQ(res1.w(), 1.0f);

    auto res2 = Vec4I::one();
    EXPECT_EQ(res2.x(), 1);
    EXPECT_EQ(res2.y(), 1);
    EXPECT_EQ(res2.z(), 1);
    EXPECT_EQ(res2.w(), 1);

    auto res3 = Vec3::forward();
    EXPECT_FLOAT_EQ(res3.x(), 0.0f);
    EXPECT_FLOAT_EQ(res3.y(), 0.0f);
    EXPECT_FLOAT_EQ(res3.z(), 1.0f);

    auto res4 = Vec3::backward();
    EXPECT_FLOAT_EQ(res4.x(), 0.0f);
    EXPECT_FLOAT_EQ(res4.y(), 0.0f);
    EXPECT_FLOAT_EQ(res4.z(), -1.0f);

    auto res5 = Vec3::right();
    EXPECT_FLOAT_EQ(res5.x(), 1.0f);
    EXPECT_FLOAT_EQ(res5.y(), 0.0f);
    EXPECT_FLOAT_EQ(res5.z(), 0.0f);

    auto res6 = Vec3::left();
    EXPECT_FLOAT_EQ(res6.x(), -1.0f);
    EXPECT_FLOAT_EQ(res6.y(), 0.0f);
    EXPECT_FLOAT_EQ(res6.z(), 0.0f);

    auto res7 = Vec3::up();
    EXPECT_FLOAT_EQ(res7.x(), 0.0f);
    EXPECT_FLOAT_EQ(res7.y(), 1.0f);
    EXPECT_FLOAT_EQ(res7.z(), 0.0f);

    auto res8 = Vec3::down();
    EXPECT_FLOAT_EQ(res8.x(), 0.0f);
    EXPECT_FLOAT_EQ(res8.y(), -1.0f);
    EXPECT_FLOAT_EQ(res8.z(), 0.0f);
  }

  TEST_F(FVectorTest, simdLength)
  {
    auto res  = v3A.lengthSq();
    auto res1 = v3A.lengthSqSIMD();
    EXPECT_FLOAT_EQ(res, res1);

    auto res2 = v3A.length();
    auto res3 = v3A.lengthSIMD();
    EXPECT_FLOAT_EQ(res2, res3);


    auto res4 = v2iB.lengthSq();
    auto res5 = v2iB.lengthSqSIMD();
    EXPECT_EQ(res4, res5);

    auto res6 = static_cast<float>(v2iB.length());
    auto res7 = v2iB.lengthSIMD();
    EXPECT_FLOAT_EQ(res6, res7);


    auto res8 = static_cast<float>(v2iB.length());
    auto res9 = v2iB.lengthEstSIMD();
    EXPECT_FLOAT_EQ(res8, res9);
  }

  TEST_F(FVectorTest, getAbs)
  {
    auto res = v3B.getAbs();
    EXPECT_FLOAT_EQ(res.x(), 1.0f);
    EXPECT_FLOAT_EQ(res.y(), 2.0f);
    EXPECT_FLOAT_EQ(res.z(), 3.0f);

    auto res1 = v2iB.getAbs();
    EXPECT_EQ(res1.x(), 2);
    EXPECT_EQ(res1.y(), 3);
  }

  TEST_F(FVectorTest, isNormalized)
  {
    auto res = v3C.isNormalized();
    EXPECT_TRUE(res);

    auto res1 = v2iB.normalize().isNormalized();
    EXPECT_TRUE(res1);

    auto res2 = v4E.normalize().isNormalized();
    EXPECT_TRUE(res2);
  }

  TEST_F(FVectorTest, getNormalized2D)
  {
    auto res = v3A.normalize2D();
    EXPECT_FLOAT_EQ(res.x(), 0.44721359f);
    EXPECT_FLOAT_EQ(res.y(), 0.89442718f);
    EXPECT_FLOAT_EQ(res.z(), 0.0f);

    auto res1 = res.isNormalized();
    EXPECT_TRUE(res1);
  }

  TEST_F(FVectorTest, distance)
  {
    auto res = v3A.distance(v3B);
    EXPECT_FLOAT_EQ(res, 7.483314773f);

    auto res1 = vec.distance(vec1);
    auto res2 = vec1.distance(vec);
    EXPECT_DOUBLE_EQ(res1, res2);

    auto res3 = vec.distanceSIMD(vec1);
    auto res4 = vec1.distanceSIMD(vec);
    EXPECT_DOUBLE_EQ(res3, res4);
  }

  TEST_F(FVectorTest, rotate)
  {
    Quat q(0.0f, 0.0f, 90.0f);
    auto res = fv.rotateSIMD(q);
    EXPECT_FLOAT_EQ(res.x(), 0.0f);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);
    EXPECT_FLOAT_EQ(res.z(), 1.0f);

    Quat q1(0.0f, 90.0f, 0.0f);
    auto res1 = uv.rotateSIMD(q1);
    EXPECT_FLOAT_EQ(res1.x(), 0.0f);
    EXPECT_FLOAT_EQ(res1.y(), 1.0f);
    EXPECT_FLOAT_EQ(res1.z(), 0.0f);

    Quat q2(90.0f, 0.0f, 0.0f);
    auto res2 = rv.rotateSIMD(q2);
    EXPECT_FLOAT_EQ(res2.x(), 1.0f);
    EXPECT_FLOAT_EQ(res2.y(), 0.0f);
    EXPECT_FLOAT_EQ(res2.z(), 0.0f);

    auto res3 = fv.rotateSIMD(q1);
    EXPECT_FLOAT_EQ(res3.x(), 1.0f);
    EXPECT_FLOAT_EQ(res3.y(), 0.0f);
    EXPECT_NEAR(res3.z(), 0.0f, 0.0001f);

    auto res4 = fv.rotateSIMD(q2);
    EXPECT_FLOAT_EQ(res4.x(), 0.0f);
    EXPECT_FLOAT_EQ(res4.y(), -1.0f);
    EXPECT_NEAR(res4.z(), 0.0f, 0.0001f);

    Quat q3(0.0f, 45.0f, 0.0f);
    auto res5 = fv.rotateSIMD(q3);
    EXPECT_NEAR(res5.x(), 0.707106, 0.00001);
    EXPECT_FLOAT_EQ(res5.y(), 0.0f);
    EXPECT_NEAR(res5.z(), 0.707106, 0.00001);

    auto res6 = vec4one.rotateSIMD(q3);
    EXPECT_DOUBLE_EQ(res6.x(), 1.4142134189605713);
    EXPECT_DOUBLE_EQ(res6.y(), 1.0);
    EXPECT_NEAR(res6.z(), 0.0, 0.00001);
    EXPECT_DOUBLE_EQ(res6.w(), 1.0);

    auto res7 = uv.rotateSIMD(Rot{180.0f, 0.0f, 0.0f});
    EXPECT_FLOAT_EQ(res7.x(), 0.0f);
    EXPECT_FLOAT_EQ(res7.y(), -1.0f);
    EXPECT_NEAR(res7.z(), 0.0f, 0.00001f);

    auto res8 = fv.rotateSIMD(359.0f, 0.0f, 0.0f);
    EXPECT_FLOAT_EQ(res8.x(), 0.0f);
    EXPECT_FLOAT_EQ(res8.y(), 0.017452609f);
    EXPECT_FLOAT_EQ(res8.z(), 0.99984765f);
  }

  TEST_F(FVectorTest, rotateNormal)
  {
    auto res = fv.rotateNormalSIMD(uv, 90);
    EXPECT_FLOAT_EQ(res.x(), 1.0f);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);
    EXPECT_NEAR(res.z(), 0.0f, 0.0001f);
  }

  TEST_F(FVectorTest, toRotator)
  {
    auto res = fv.toRotator();
    EXPECT_FLOAT_EQ(res.pitch(), 0.0f);
    EXPECT_FLOAT_EQ(res.yaw(), 0.0f);
    EXPECT_FLOAT_EQ(res.roll(), 0.0f);

    auto res1 = rv.toRotator();
    EXPECT_FLOAT_EQ(res1.pitch(), 0.0f);
    EXPECT_FLOAT_EQ(res1.yaw(), 90.0f);
    EXPECT_FLOAT_EQ(res1.roll(), 0.0f);

    auto res2 = uv.toRotator();
    EXPECT_FLOAT_EQ(res2.pitch(), 90.0f);
    EXPECT_FLOAT_EQ(res2.yaw(), 0.0f);
    EXPECT_FLOAT_EQ(res2.roll(), 0.0f);

    auto res3 = bv.normalize().toRotator();
    EXPECT_FLOAT_EQ(res3.pitch(), 45.0f);
    EXPECT_FLOAT_EQ(res3.yaw(), 180.0f);
    EXPECT_FLOAT_EQ(res3.roll(), 0.0f);
  }

  TEST_F(FVectorTest, toQuat)
  {
    auto res = fv.rotateSIMD(rv.toQuat());
    EXPECT_FLOAT_EQ(res.x(), 1.0f);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);
    EXPECT_NEAR(res.z(), 0.0f, 0.00001f);

    auto res1 = rv.rotateSIMD(rv.toQuat());
    EXPECT_NEAR(res1.x(), 0.0f, 0.00001f);
    EXPECT_FLOAT_EQ(res1.y(), 0.0f);
    EXPECT_FLOAT_EQ(res1.z(), -1.0f);
  }

  TEST_F(FVectorTest, quatSlerpAndRotatingTest)
  {
    auto q   = fv.toQuat();
    auto q1  = rv.toQuat();
    auto q3  = q.slerpSIMD(q1, 0.5f);
    auto res = fv.rotateSIMD(q3);
    EXPECT_FLOAT_EQ(res.x(), 0.70710683f);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);
    EXPECT_FLOAT_EQ(res.z(), 0.70710683f);
  }

  TEST_F(FVectorTest, vectorLerp)
  {
    auto res = l1.lerpSIMD(l2, 0.5f);
    EXPECT_FLOAT_EQ(res.x(), 0.0f);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);
    EXPECT_FLOAT_EQ(res.z(), 0.0f);

    auto res1 = l1.lerpSIMD(l2, 0.25f);
    EXPECT_FLOAT_EQ(res1.x(), 50.0f);
    EXPECT_FLOAT_EQ(res1.y(), 50.0f);
    EXPECT_FLOAT_EQ(res1.z(), 50.0f);
  }

  TEST_F(FVectorTest, quatMultiplyAndRotateVector)
  {
    Quat q{0.0f, 90.0f, 0.0f};
    Quat q1{0.0f, 90.0f, 0.0f};
    auto q3  = q * q1;
    auto res = fv.rotateSIMD(q3);
    EXPECT_NEAR(res.x(), 0.0f, 0.00001);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);
    EXPECT_FLOAT_EQ(res.z(), -1.0f);
  }

  TEST_F(FVectorTest, clampLength)
  {
    auto clampedVec = l1.clampLengthSIMD(0.0f, 3.0f);
    auto res        = clampedVec.lengthSIMD();
    EXPECT_FLOAT_EQ(res, 3.0f);

    auto cv   = v4B.clampLengthSIMD(0.3f, 0.5f);
    auto res1 = cv.lengthSIMD();
    EXPECT_FLOAT_EQ(res1, 0.5f);
  }

  TEST_F(FVectorTest, orthogonal)
  {
    auto res = fv.orthogonal();
    EXPECT_FLOAT_EQ(res.x(), 1.0f);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);
    EXPECT_FLOAT_EQ(res.z(), 0.0f);
  }

  TEST_F(FVectorTest, reflect)
  {
    Vec2 v{1.0f, 0.0f};
    Vec2 normal{0.0f, 1.0f};

    auto res = v.reflect(normal);

    EXPECT_FLOAT_EQ(res.x(), 1.0f);
    EXPECT_FLOAT_EQ(res.y(), 0.0f);

    Vec3 v1{0.0f, 1.0f, 0.0f};
    Vec3 normal1{0.0f, 1.0f, 0.0f};

    auto res1 = v1.reflect(normal1);

    EXPECT_FLOAT_EQ(res1.x(), 0.0f);
    EXPECT_FLOAT_EQ(res1.y(), -1.0f);
    EXPECT_FLOAT_EQ(res1.z(), 0.0f);

    Vec3 v2{1.0f, -1.0f, 0.0f};
    Vec3 normal2{0.0f, 1.0f, 0.0f};

    auto result2 = v2.reflect(normal2);

    EXPECT_FLOAT_EQ(result2.x(), 1.0f);
    EXPECT_FLOAT_EQ(result2.y(), 1.0f);
    EXPECT_FLOAT_EQ(result2.z(), 0.0f);
  }

  TEST_F(FVectorTest, randomVec)
  {
    //given
    auto resV = math::createRandomVec3(0.0f, 1.0f);
    //then
    EXPECT_GE(resV.x(), 0.0f);
    EXPECT_LE(resV.x(), 1.0f);
    EXPECT_GE(resV.y(), 0.0f);
    EXPECT_LE(resV.y(), 1.0f);
    EXPECT_GE(resV.z(), 0.0f);
    EXPECT_LE(resV.z(), 1.0f);
  }

  TEST_F(FVectorTest, randomVecD)
  {
    //given
    auto resV = math::createRandomVec2D(0.0, 1.0, 2.0, 3.0);
    //then
    EXPECT_GE(resV.x(), 0.0);
    EXPECT_LE(resV.x(), 1.0);
    EXPECT_GE(resV.y(), 2.0);
    EXPECT_LE(resV.y(), 3.0);
  }

  TEST_F(FVectorTest, randomVecI)
  {
    //given
    auto resV = math::createRandomVec4I(0, 5, 5, 10, 20, 50, 100, 200);
    //then
    EXPECT_GE(resV.x(), 0);
    EXPECT_LE(resV.x(), 5);
    EXPECT_GE(resV.y(), 5);
    EXPECT_LE(resV.y(), 10);
    EXPECT_GE(resV.z(), 20);
    EXPECT_LE(resV.z(), 50);
    EXPECT_GE(resV.w(), 100);
    EXPECT_LE(resV.w(), 200);
  }
}