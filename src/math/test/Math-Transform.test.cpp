//#include <gtest/gtest.h>
//import Math;
//
//struct TransformTests : testing::Test
//{
//  Trans transform{};
//  Trans tr{};
//  Trans tr1{Vec3{100.0f, 100.0f, 100.0f}, Quat{0.0f, 90.0, 0.0f}, Vec3{1.0f, 1.0f, 1.0f}};
//  Trans tr2{Vec3{100.0f, 100.0f, 100.0f}, Quat{0.0f, 90.0, 0.0f}, Vec3{1.0f, 1.0f, 1.0f}};
//  Trans tr3{Vec3{100.0f, 100.0f, 100.0f}, Quat{90.0f, 0.0, 0.0f}, Vec3{1.0f, 1.0f, 1.0f}};
//  TransformTests() {}
//};
//
//TEST_F(TransformTests, WorldMatrixIdentity)
//{
//  DirectX::XMMATRIX expectedIdentity = DirectX::XMMatrixIdentity();
//  EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[0], transform.WorldMatrix().r[0]));
//  EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[1], transform.WorldMatrix().r[1]));
//  EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[2], transform.WorldMatrix().r[2]));
//  EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[3], transform.WorldMatrix().r[3]));
//}
//
//TEST_F(TransformTests, WorldMatrixNonIdentity)
//{
//  transform.Location() = Vec3(1.0f, 2.0f, 3.0f);
//  transform.Scale()    = Vec3(2.0f, 2.0f, 2.0f);
//  transform.Rotation() = Math::CreateQuatFromAxisAngleRadians(Vec3(0.0f, 1.0f, 0.0f), DirectX::XM_PIDIV2);
//
//  DirectX::XMMATRIX scaleMatrix       = DirectX::XMMatrixScaling(2.0f, 2.0f, 2.0f);
//  DirectX::XMMATRIX rotationMatrix    = DirectX::XMMatrixRotationY(DirectX::XM_PIDIV2);
//  DirectX::XMMATRIX translationMatrix = DirectX::XMMatrixTranslation(1.0f, 2.0f, 3.0f);
//  DirectX::XMMATRIX expected          = scaleMatrix * rotationMatrix * translationMatrix;
//
//  EXPECT_TRUE(DirectX::XMVector4NearEqual(
//      expected.r[0],
//      transform.WorldMatrix().r[0],
//      DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
//  EXPECT_TRUE(DirectX::XMVector4NearEqual(
//      expected.r[1],
//      transform.WorldMatrix().r[1],
//      DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
//  EXPECT_TRUE(DirectX::XMVector4NearEqual(
//      expected.r[2],
//      transform.WorldMatrix().r[2],
//      DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
//  EXPECT_TRUE(DirectX::XMVector4NearEqual(
//      expected.r[3],
//      transform.WorldMatrix().r[3],
//      DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
//}
//
//TEST_F(TransformTests, LookAtMatrixIdentity)
//{
//  DirectX::XMMATRIX expectedIdentity = DirectX::XMMatrixLookAtLH(
//      DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f),
//      DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 1.0f),
//      DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 1.0f));
//  EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[0], transform.LookAtMatrix().r[0]));
//  EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[1], transform.LookAtMatrix().r[1]));
//  EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[2], transform.LookAtMatrix().r[2]));
//  EXPECT_TRUE(DirectX::XMVector4Equal(expectedIdentity.r[3], transform.LookAtMatrix().r[3]));
//}
//
//TEST_F(TransformTests, LookAtMatrixNonIdentity)
//{
//  transform.Location() = Vec3(5.0f, 3.0f, 2.0f);
//  transform.Rotation() = Quat{DirectX::XM_PIDIV4, DirectX::XM_PIDIV4, 0.0f};
//
//  DirectX::XMMATRIX expected = DirectX::XMMatrixLookAtLH(
//      DirectX::XMVectorSet(5.0f, 3.0f, 2.0f, 1.0f),
//      DirectX::XMVectorAdd(
//          DirectX::XMVectorSet(5.0f, 3.0f, 2.0f, 1.0f),
//          Math::RotatedForwardVec(transform.Rotation()).ToSIMD()),
//      Math::RotatedUpVec(transform.Rotation()).ToSIMD());
//
//  EXPECT_TRUE(DirectX::XMVector4NearEqual(
//      expected.r[0],
//      transform.LookAtMatrix().r[0],
//      DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
//  EXPECT_TRUE(DirectX::XMVector4NearEqual(
//      expected.r[1],
//      transform.LookAtMatrix().r[1],
//      DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
//  EXPECT_TRUE(DirectX::XMVector4NearEqual(
//      expected.r[2],
//      transform.LookAtMatrix().r[2],
//      DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
//  EXPECT_TRUE(DirectX::XMVector4NearEqual(
//      expected.r[3],
//      transform.LookAtMatrix().r[3],
//      DirectX::XMVectorSet(0.0001f, 0.0001f, 0.0001f, 0.0001f)));
//}
//
//TEST_F(TransformTests, GetDirectionVectors)
//{
//  transform.Rotation() = Quat{0.0f, 90.0f, 0.0f};
//  auto forwVec         = transform.ForwardVector();
//
//  EXPECT_FLOAT_EQ(forwVec.X(), 1.0f);
//  EXPECT_FLOAT_EQ(forwVec.Y(), 0.0f);
//  EXPECT_NEAR(forwVec.Z(), 0.0f, 0.00001f);
//
//  transform.Rotation() *= Quat{0.0f, 90.0f, 0.0f};
//  auto forwVec1 = transform.ForwardVector();
//  EXPECT_NEAR(forwVec1.X(), 0.0f, 0.000001f);
//  EXPECT_FLOAT_EQ(forwVec1.Y(), 0.0f);
//  EXPECT_NEAR(forwVec1.Z(), -1.0f, 0.000001f);
//
//  transform.Rotation() *= Quat{0.0f, 90.0f, 0.0f};
//  auto forwVec2 = transform.ForwardVector();
//  EXPECT_NEAR(forwVec2.X(), -1.0f, 0.000001f);
//  EXPECT_NEAR(forwVec2.Y(), 0.0f, 0.000001f);
//  EXPECT_NEAR(forwVec2.Z(), 0.0f, 0.000001f);
//}
//
//TEST_F(TransformTests, Compare)
//{
//  auto res = (transform == tr);
//  EXPECT_TRUE(res);
//
//  auto res1 = (tr1 == tr2);
//  EXPECT_TRUE(res1);
//
//  auto res2 = (tr2 != tr3);
//  EXPECT_TRUE(res2);
//}
//
