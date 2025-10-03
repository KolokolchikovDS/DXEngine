#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>
#include <gtest/gtest.h>

import Engine.Foundation.Math;

namespace mathTest
{
  struct FTransformTests : testing::Test
  {
    Trans transform{};
    Trans tr{};
    Trans tr1{Vec3{100.0f, 100.0f, 100.0f}, Quat{0.0f, 90.0, 0.0f}, Vec3{1.0f, 1.0f, 1.0f}};
    Trans tr2{Vec3{100.0f, 100.0f, 100.0f}, Quat{0.0f, 90.0, 0.0f}, Vec3{1.0f, 1.0f, 1.0f}};
    Trans tr3{Vec3{100.0f, 100.0f, 100.0f}, Quat{90.0f, 0.0, 0.0f}, Vec3{1.0f, 1.0f, 1.0f}};

    FTransformTests()
    {
    }
  };

  TEST_F(FTransformTests, worldMatrixIdentity)
  {
    DirectX::XMMATRIX expectedIdentity = DirectX::XMMatrixIdentity();
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[0], transform.worldMatrix().row0()));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[1], transform.worldMatrix().row1()));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[2], transform.worldMatrix().row2()));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[3], transform.worldMatrix().row3()));
  }

  TEST_F(FTransformTests, worldMatrixNonIdentity)
  {
    transform.location() = Vec3(1.0f, 2.0f, 3.0f);
    transform.scale()    = Vec3(2.0f, 2.0f, 2.0f);
    transform.rotation() = math::createQuatFromAxisAngleRadians(Vec3(0.0f, 1.0f, 0.0f), DirectX::XM_PIDIV2);

    DirectX::XMMATRIX scaleMatrix       = DirectX::XMMatrixScaling(2.0f, 2.0f, 2.0f);
    DirectX::XMMATRIX rotationMatrix    = DirectX::XMMatrixRotationY(DirectX::XM_PIDIV2);
    DirectX::XMMATRIX translationMatrix = DirectX::XMMatrixTranslation(1.0f, 2.0f, 3.0f);
    DirectX::XMMATRIX expected          = scaleMatrix * rotationMatrix * translationMatrix;

    EXPECT_TRUE(
        DirectX::XMVector4NearEqual(
          expected.r[0],
          transform.worldMatrix().row0(),
          DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(
        DirectX::XMVector4NearEqual(
          expected.r[1],
          transform.worldMatrix().row1(),
          DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(
        DirectX::XMVector4NearEqual(
          expected.r[2],
          transform.worldMatrix().row2(),
          DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(
        DirectX::XMVector4NearEqual(
          expected.r[3],
          transform.worldMatrix().row3(),
          DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
  }

  TEST_F(FTransformTests, lookAtMatrixIdentity)
  {
    DirectX::XMMATRIX expectedIdentity = DirectX::XMMatrixLookAtLH(
        DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f),
        DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 1.0f),
        DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[0], transform.lookAtMatrix().row0()));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[1], transform.lookAtMatrix().row1()));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[2], transform.lookAtMatrix().row2()));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[3], transform.lookAtMatrix().row3()));
  }

  TEST_F(FTransformTests, lookAtMatrixNonIdentity)
  {
    transform.location() = Vec3(5.0f, 3.0f, 2.0f);
    transform.rotation() = Quat{DirectX::XM_PIDIV4, DirectX::XM_PIDIV4, 0.0f};

    DirectX::XMMATRIX expected = DirectX::XMMatrixLookAtLH(
        DirectX::XMVectorSet(5.0f, 3.0f, 2.0f, 1.0f),
        DirectX::XMVectorAdd(
            DirectX::XMVectorSet(5.0f, 3.0f, 2.0f, 1.0f),
            math::rotatedForwardVec(transform.rotation()).toSIMD()),
        math::rotatedUpVec(transform.rotation()).toSIMD());

    EXPECT_TRUE(
        DirectX::XMVector4NearEqual(
          expected.r[0],
          transform.lookAtMatrix().row0(),
          DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(
        DirectX::XMVector4NearEqual(
          expected.r[1],
          transform.lookAtMatrix().row1(),
          DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(
        DirectX::XMVector4NearEqual(
          expected.r[2],
          transform.lookAtMatrix().row2(),
          DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(
        DirectX::XMVector4NearEqual(
          expected.r[3],
          transform.lookAtMatrix().row3(),
          DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
  }

  TEST_F(FTransformTests, getDirectionVectors)
  {
    transform.rotation() = Quat{0.0f, 90.0f, 0.0f};
    auto forwVec         = transform.forwardVector();

    EXPECT_FLOAT_EQ(forwVec.x(), 1.0f);
    EXPECT_FLOAT_EQ(forwVec.y(), 0.0f);
    EXPECT_NEAR(forwVec.z(), 0.0f, 0.00001f);

    transform.rotation() *= Quat{0.0f, 90.0f, 0.0f};
    auto forwVec1 = transform.forwardVector();
    EXPECT_NEAR(forwVec1.x(), 0.0f, 0.000001f);
    EXPECT_FLOAT_EQ(forwVec1.y(), 0.0f);
    EXPECT_NEAR(forwVec1.z(), -1.0f, 0.000001f);

    transform.rotation() *= Quat{0.0f, 90.0f, 0.0f};
    auto forwVec2 = transform.forwardVector();
    EXPECT_NEAR(forwVec2.x(), -1.0f, 0.000001f);
    EXPECT_NEAR(forwVec2.y(), 0.0f, 0.000001f);
    EXPECT_NEAR(forwVec2.z(), 0.0f, 0.000001f);
  }

  TEST_F(FTransformTests, compare)
  {
    auto res = (transform == tr);
    EXPECT_TRUE(res);

    auto res1 = (tr1 == tr2);
    EXPECT_TRUE(res1);

    auto res2 = (tr2 != tr3);
    EXPECT_TRUE(res2);
  }

  TEST_F(FTransformTests, resetToIdentity)
  {
    // given
    transform.location() = Vec3{10.0f, -5.0f, 3.0f};
    transform.scale()    = Vec3{2.0f, 3.0f, 4.0f};
    transform.rotation() = Quat{45.0f, 30.0f, 15.0f};
    // when
    transform.reset();
    // then
    EXPECT_FLOAT_EQ(transform.location().x(), 0.0f);
    EXPECT_FLOAT_EQ(transform.location().y(), 0.0f);
    EXPECT_FLOAT_EQ(transform.location().z(), 0.0f);
    EXPECT_FLOAT_EQ(transform.scale().x(), 1.0f);
    EXPECT_FLOAT_EQ(transform.scale().y(), 1.0f);
    EXPECT_FLOAT_EQ(transform.scale().z(), 1.0f);
    // rotation identity quaternion is (0,0,0,1)
    EXPECT_FLOAT_EQ(transform.rotation().x(), 0.0f);
    EXPECT_FLOAT_EQ(transform.rotation().y(), 0.0f);
    EXPECT_FLOAT_EQ(transform.rotation().z(), 0.0f);
    EXPECT_FLOAT_EQ(transform.rotation().w(), 1.0f);
  }

  TEST_F(FTransformTests, gettersSettersAffectWorldMatrix)
  {
    // given
    transform.location() = Vec3{3.0f, 4.0f, 5.0f};
    transform.scale()    = Vec3{1.5f, 2.0f, 0.5f};
    transform.rotation() = Quat{0.0f, 45.0f, 0.0f};
    // when
    auto wm                    = transform.worldMatrix();
    DirectX::XMMATRIX expected =
        DirectX::XMMatrixScaling(1.5f, 2.0f, 0.5f) *
        DirectX::XMMatrixRotationY(DirectX::XMConvertToRadians(45.0f)) *
        DirectX::XMMatrixTranslation(3.0f, 4.0f, 5.0f);
    // then
    auto eps = DirectX::XMVectorSet(1e-4f, 1e-4f, 1e-4f, 1e-4f);
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[0], wm.row0(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[1], wm.row1(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[2], wm.row2(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[3], wm.row3(), eps));
  }

  TEST_F(FTransformTests, isNearEqualPositiveAndNegative)
  {
    // given
    Trans a{Vec3{1.0f, 2.0f, 3.0f}, Quat{10.0f, 20.0f, 30.0f}, Vec3{1.0f, 1.0f, 1.0f}};
    Trans b{Vec3{1.00005f, 2.00005f, 2.99995f}, Quat{10.00005f, 20.00005f, 29.99995f}, Vec3{1.00005f, 0.99995f, 1.0f}};
    Trans c{Vec3{1.01f, 2.0f, 3.0f}, Quat{10.0f, 20.2f, 30.0f}, Vec3{1.0f, 1.0f, 0.98f}};
    // when
    bool near_ab = a.isNearEqual(b, 1e-3f);
    bool near_ac = a.isNearEqual(c, 1e-3f);
    // then
    EXPECT_TRUE(near_ab);
    EXPECT_FALSE(near_ac);
  }

  TEST_F(FTransformTests, directionVectorsOrthogonalityIdentity)
  {
    // given
    // when
    auto f = transform.forwardVector();
    auto r = transform.rightVector();
    auto u = transform.upVector();
    // then
    // Forward = (0,0,1), Right = (1,0,0), Up = (0,1,0)
    EXPECT_FLOAT_EQ(f.x(), 0.0f);
    EXPECT_FLOAT_EQ(f.y(), 0.0f);
    EXPECT_FLOAT_EQ(f.z(), 1.0f);
    EXPECT_FLOAT_EQ(r.x(), 1.0f);
    EXPECT_FLOAT_EQ(r.y(), 0.0f);
    EXPECT_FLOAT_EQ(r.z(), 0.0f);
    EXPECT_FLOAT_EQ(u.x(), 0.0f);
    EXPECT_FLOAT_EQ(u.y(), 1.0f);
    EXPECT_FLOAT_EQ(u.z(), 0.0f);
  }

  TEST_F(FTransformTests, directionVectorsWithRotationY90)
  {
    // given
    transform.rotation() = Quat{0.0f, 90.0f, 0.0f};
    // when
    auto f = transform.forwardVector();
    auto r = transform.rightVector();
    auto u = transform.upVector();
    // then
    // Yaw +90: Forward -> +X, Right -> -Z, Up -> +Y
    EXPECT_NEAR(f.x(), 1.0f, 1e-6f);
    EXPECT_NEAR(f.y(), 0.0f, 1e-6f);
    EXPECT_NEAR(f.z(), 0.0f, 1e-6f);
    EXPECT_NEAR(r.x(), 0.0f, 1e-6f);
    EXPECT_NEAR(r.y(), 0.0f, 1e-6f);
    EXPECT_NEAR(r.z(), -1.0f, 1e-6f);
    EXPECT_NEAR(u.x(), 0.0f, 1e-6f);
    EXPECT_NEAR(u.y(), 1.0f, 1e-6f);
    EXPECT_NEAR(u.z(), 0.0f, 1e-6f);
  }

  TEST_F(FTransformTests, worldMatrixWithNonUniformScale)
  {
    // given
    transform.location() = Vec3{0.0f, 0.0f, 0.0f};
    transform.rotation() = Quat{0.0f, 0.0f, 0.0f};
    transform.scale()    = Vec3{2.0f, 3.0f, 4.0f};
    // when
    auto wm = transform.worldMatrix();
    // then
    DirectX::XMFLOAT4X4 m{};
    DirectX::XMStoreFloat4x4(&m, wm.native());
    EXPECT_NEAR(m._11, 2.0f, 1e-6f);
    EXPECT_NEAR(m._22, 3.0f, 1e-6f);
    EXPECT_NEAR(m._33, 4.0f, 1e-6f);
    EXPECT_NEAR(m._41, 0.0f, 1e-6f);
    EXPECT_NEAR(m._42, 0.0f, 1e-6f);
    EXPECT_NEAR(m._43, 0.0f, 1e-6f);
  }

  TEST_F(FTransformTests, worldMatrixTranslationOnly)
  {
    // given
    transform.reset();
    transform.location() = Vec3{-5.0f, 2.5f, 10.0f};
    // when
    auto wm = transform.worldMatrix();
    // then
    DirectX::XMFLOAT4X4 m{};
    DirectX::XMStoreFloat4x4(&m, wm.native());
    EXPECT_NEAR(m._41, -5.0f, 1e-6f);
    EXPECT_NEAR(m._42, 2.5f, 1e-6f);
    EXPECT_NEAR(m._43, 10.0f, 1e-6f);
    EXPECT_NEAR(m._11, 1.0f, 1e-6f);
    EXPECT_NEAR(m._22, 1.0f, 1e-6f);
    EXPECT_NEAR(m._33, 1.0f, 1e-6f);
  }

  TEST_F(FTransformTests, worldMatrixRotationOnly)
  {
    // given
    transform.reset();
    transform.rotation() = Quat{0.0f, 90.0f, 0.0f};
    // when
    auto wm = transform.worldMatrix();
    // then
    // Should be a pure rotation matrix with zeros in translation and ones in scale diagonal after rotation is applied
    DirectX::XMFLOAT4X4 m{};
    DirectX::XMStoreFloat4x4(&m, wm.native());
    EXPECT_NEAR(m._41, 0.0f, 1e-6f);
    EXPECT_NEAR(m._42, 0.0f, 1e-6f);
    EXPECT_NEAR(m._43, 0.0f, 1e-6f);
    // Check orthonormality roughly: columns lengths ~ 1
    float c0 = std::sqrt(m._11 * m._11 + m._21 * m._21 + m._31 * m._31);
    float c1 = std::sqrt(m._12 * m._12 + m._22 * m._22 + m._32 * m._32);
    float c2 = std::sqrt(m._13 * m._13 + m._23 * m._23 + m._33 * m._33);
    EXPECT_NEAR(c0, 1.0f, 1e-4f);
    EXPECT_NEAR(c1, 1.0f, 1e-4f);
    EXPECT_NEAR(c2, 1.0f, 1e-4f);
  }

  TEST_F(FTransformTests, compareEqualsAndNotEquals)
  {
    // given
    Trans a{Vec3{1.0f, 2.0f, 3.0f}, Quat{0.0f, 45.0f, 0.0f}, Vec3{2.0f, 2.0f, 2.0f}};
    Trans b{Vec3{1.0f, 2.0f, 3.0f}, Quat{0.0f, 45.0f, 0.0f}, Vec3{2.0f, 2.0f, 2.0f}};
    Trans c{Vec3{1.0f, 2.0f, 3.001f}, Quat{0.0f, 45.0f, 0.0f}, Vec3{2.0f, 2.0f, 2.0f}};
    // when
    bool eq  = (a == b);
    bool neq = (a != c);
    // then
    EXPECT_TRUE(eq);
    EXPECT_TRUE(neq);
  }

  TEST_F(FTransformTests, lookAtMatrixFacingForwardAfterRotation)
  {
    // given
    transform.reset();
    transform.location() = Vec3{0.0f, 0.0f, 0.0f};
    transform.rotation() = Quat{0.0f, 90.0f, 0.0f};
    // when
    auto lm = transform.lookAtMatrix();
    // then
    // Eye at origin, looking to +X, up +Y
    DirectX::XMMATRIX expected = DirectX::XMMatrixLookAtLH(
        DirectX::XMVectorZero(),
        DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f),
        DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    auto eps = DirectX::XMVectorSet(1e-4f, 1e-4f, 1e-4f, 1e-4f);
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[0], lm.row0(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[1], lm.row1(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[2], lm.row2(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[3], lm.row3(), eps));
  }

  TEST_F(FTransformTests, toStringContainsAllSections)
  {
    // given
    transform.location() = Vec3{1.0f, 2.0f, 3.0f};
    transform.rotation() = Quat{10.0f, 20.0f, 30.0f};
    transform.scale()    = Vec3{2.0f, 2.0f, 2.0f};
    // when
    auto s = transform.toString();
    // then
    EXPECT_NE(s.find("Location:"), std::string::npos);
    EXPECT_NE(s.find("Rotation:"), std::string::npos);
    EXPECT_NE(s.find("Scale:"), std::string::npos);
  }

  TEST_F(FTransformTests, directionVectorsAreUnitLength)
  {
    // given
    transform.rotation() = Quat{30.0f, 60.0f, 15.0f};
    // when
    auto f  = transform.forwardVector();
    auto r  = transform.rightVector();
    auto u  = transform.upVector();
    auto lf = std::sqrt(f.x() * f.x() + f.y() * f.y() + f.z() * f.z());
    auto lr = std::sqrt(r.x() * r.x() + r.y() * r.y() + r.z() * r.z());
    auto lu = std::sqrt(u.x() * u.x() + u.y() * u.y() + u.z() * u.z());
    // then
    EXPECT_NEAR(lf, 1.0f, 1e-5f);
    EXPECT_NEAR(lr, 1.0f, 1e-5f);
    EXPECT_NEAR(lu, 1.0f, 1e-5f);
  }

  TEST_F(FTransformTests, lookAtMatrixTranslationEffect)
  {
    // given
    transform.reset();
    transform.location() = Vec3{2.0f, -3.0f, 5.0f};
    // when
    auto lm = transform.lookAtMatrix();
    // then
    DirectX::XMMATRIX expected = DirectX::XMMatrixLookAtLH(
        DirectX::XMVectorSet(2.0f, -3.0f, 5.0f, 1.0f),
        DirectX::XMVectorSet(2.0f, -3.0f, 6.0f, 1.0f),
        DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    auto eps = DirectX::XMVectorSet(1e-4f, 1e-4f, 1e-4f, 1e-4f);
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[0], lm.row0(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[1], lm.row1(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[2], lm.row2(), eps));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(expected.r[3], lm.row3(), eps));
  }
}