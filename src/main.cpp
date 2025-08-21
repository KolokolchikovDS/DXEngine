#include <gtest/gtest.h>

import Math;
import std;

struct VectorTest : public testing::Test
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

  VectorTest() {}
};

TEST_F(VectorTest, Getters)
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

TEST_F(VectorTest, Dot)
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

TEST_F(VectorTest, ToSting)
{
  auto res = v3A.toString();
  EXPECT_STREQ(res.c_str(), "X: 1.000000 Y: 2.000000 Z: 3.000000");
}

TEST_F(VectorTest, Cross)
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



int main(int argc, char** argv)
{
  testing::InitGoogleTest(&argc, argv);

  return RUN_ALL_TESTS();
}