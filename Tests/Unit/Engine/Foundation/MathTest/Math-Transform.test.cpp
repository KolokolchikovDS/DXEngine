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
    FTransformTests() {}
  };

  TEST_F(FTransformTests, worldMatrixIdentity)
  {
    DirectX::XMMATRIX expectedIdentity = DirectX::XMMatrixIdentity();
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[0], transform.worldMatrix().r[0]));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[1], transform.worldMatrix().r[1]));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[2], transform.worldMatrix().r[2]));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[3], transform.worldMatrix().r[3]));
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

    EXPECT_TRUE(DirectX::XMVector4NearEqual(
        expected.r[0],
        transform.worldMatrix().r[0],
        DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(
        expected.r[1],
        transform.worldMatrix().r[1],
        DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(
        expected.r[2],
        transform.worldMatrix().r[2],
        DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(
        expected.r[3],
        transform.worldMatrix().r[3],
        DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
  }

  TEST_F(FTransformTests, lookAtMatrixIdentity)
  {
    DirectX::XMMATRIX expectedIdentity = DirectX::XMMatrixLookAtLH(
        DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f),
        DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 1.0f),
        DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[0], transform.lookAtMatrix().r[0]));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[1], transform.lookAtMatrix().r[1]));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[2], transform.lookAtMatrix().r[2]));
    EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[3], transform.lookAtMatrix().r[3]));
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

    EXPECT_TRUE(DirectX::XMVector4NearEqual(
        expected.r[0],
        transform.lookAtMatrix().r[0],
        DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(
        expected.r[1],
        transform.lookAtMatrix().r[1],
        DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(
        expected.r[2],
        transform.lookAtMatrix().r[2],
        DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
    EXPECT_TRUE(DirectX::XMVector4NearEqual(
        expected.r[3],
        transform.lookAtMatrix().r[3],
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
}