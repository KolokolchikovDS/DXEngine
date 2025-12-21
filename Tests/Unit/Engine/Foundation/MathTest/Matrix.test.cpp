#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>
#include <gtest/gtest.h>

import Engine.Foundation.Math;

namespace mathTest
{
  namespace
  {
    using math::CMatrix;
    using math::createTranslationMatrix;
    using math::createScalingMatrix;
    using math::createRotationMatrixFromRotator;
    using math::createRotationMatrixFromQuat;
    using math::createLookAtMatrix;
    using math::createWorldMatrix;
    using math::createWorldMatrixTRS;
    using math::createLookToMatrix;
    using math::createViewMatrixFromTarget;
    using math::createPerspectiveFovLH;
    using math::createOrthoLH;
    using math::createRotationAxis;

    inline bool near_equal(const CMatrix& a, const CMatrix& b, float epsilon = 1e-5f)
    {
      using namespace DirectX;
      const XMMATRIX am = a.native();
      const XMMATRIX bm = b.native();
      const XMVECTOR e = XMVectorReplicate(epsilon);
      return XMVector4NearEqual(am.r[0], bm.r[0], e)
          && XMVector4NearEqual(am.r[1], bm.r[1], e)
          && XMVector4NearEqual(am.r[2], bm.r[2], e)
          && XMVector4NearEqual(am.r[3], bm.r[3], e);
    }
  }

  struct FMatrixTests : testing::Test
  {
  };

  TEST(FMatrix, identity_and_reset)
  {
    using namespace DirectX;

    math::CMatrix m;
    EXPECT_TRUE(m.isIdentity());

    m = CMatrix{XMMatrixTranslation(1.f, 2.f, 3.f)};
    EXPECT_FALSE(m.isIdentity());

    m.reset();
    EXPECT_TRUE(m.isIdentity());
    EXPECT_FALSE(m.isNaN());
  }

  TEST(FMatrix, rows_identity)
  {
    using namespace DirectX;

    CMatrix m;
    EXPECT_TRUE(XMVector4Equal(m.row0(), g_XMIdentityR0));
    EXPECT_TRUE(XMVector4Equal(m.row1(), g_XMIdentityR1));
    EXPECT_TRUE(XMVector4Equal(m.row2(), g_XMIdentityR2));
    EXPECT_TRUE(XMVector4Equal(m.row3(), g_XMIdentityR3));
  }

  TEST(FMatrix, transpose_roundtrip)
  {
    using namespace DirectX;

    XMMATRIX a = XMMatrixScaling(2.f, 3.f, 4.f)
               * XMMatrixRotationRollPitchYaw(0.1f, 0.2f, 0.3f)
               * XMMatrixTranslation(5.f, 6.f, 7.f);

    CMatrix m{a};
    CMatrix tt = m.transpose().transpose();
    EXPECT_TRUE(near_equal(m, tt));
  }

  TEST(FMatrix, determinant_and_inverse_regular)
  {
    using namespace DirectX;

    XMMATRIX a = XMMatrixScaling(2.f, 3.f, 4.f)
               * XMMatrixRotationX(0.5f)
               * XMMatrixTranslation(7.f, -3.f, 2.f);

    CMatrix m{a};

    float det = m.determinant();
    EXPECT_NEAR(det, 2.f * 3.f * 4.f, 1e-4f);

    auto invOpt = m.inverse();
    ASSERT_TRUE(invOpt != CMatrix{});
    CMatrix inv = *invOpt;

    CMatrix prod = m * inv;
    EXPECT_TRUE(near_equal(prod, CMatrix{XMMatrixIdentity()}));

    CMatrix invUnsafe = m.inverseUnsafe();
    EXPECT_TRUE(near_equal(inv, invUnsafe));
  }

  TEST(FMatrix, inverse_singular)
  {
    using namespace DirectX;

    CMatrix m{XMMatrixScaling(0.f, 1.f, 1.f)};
    EXPECT_NEAR(m.determinant(), 0.f, 1e-6f);

    auto invOpt = m.inverse();
    EXPECT_FALSE(invOpt.has_value());

    CMatrix invUnsafe = m.inverseUnsafe();
    EXPECT_TRUE(invUnsafe.isNaN());
  }

  TEST(FMatrix, multiply_and_multiply_transpose)
  {
    using namespace DirectX;

    CMatrix a{XMMatrixRotationY(0.25f) * XMMatrixTranslation(1.f, 2.f, 3.f)};
    CMatrix b{XMMatrixScaling(2.f, 3.f, 4.f) * XMMatrixRotationZ(-0.5f)};

    CMatrix c1 = a * b;
    CMatrix cExpected{XMMatrixMultiply(a.native(), b.native())};
    EXPECT_TRUE(near_equal(c1, cExpected));

    CMatrix a2 = a;
    a2 *= b;
    EXPECT_TRUE(near_equal(a2, cExpected));

    CMatrix mt = a.multiplyTranspose(b);
    CMatrix mtExpected{XMMatrixMultiplyTranspose(a.native(), b.native())};
    EXPECT_TRUE(near_equal(mt, mtExpected));
  }

  TEST(FMatrix, is_nan_detection)
  {
    using namespace DirectX;
    CMatrix ok{XMMatrixIdentity()};
    EXPECT_FALSE(ok.isNaN());

    CMatrix singular{XMMatrixScaling(0.f, 0.f, 0.f)};
    CMatrix inv = singular.inverseUnsafe();
    EXPECT_TRUE(inv.isNaN());
  }

  TEST(FMatrixUtils, translation_transforms_point)
  {
    using namespace DirectX;

    Vec3 p{1.f, 2.f, 3.f};
    Vec3 t{10.f, 20.f, 30.f};

    CMatrix m = createTranslationMatrix(t);
    XMVECTOR tp = XMVector3TransformCoord(p.toSIMD(), m.native());

    XMFLOAT3 res{};
    XMStoreFloat3(&res, tp);
    EXPECT_NEAR(res.x, 11.f, 1e-5f);
    EXPECT_NEAR(res.y, 22.f, 1e-5f);
    EXPECT_NEAR(res.z, 33.f, 1e-5f);

    CMatrix expected{XMMatrixTranslation(t.x(), t.y(), t.z())};
    EXPECT_TRUE(near_equal(m, expected));
  }

  TEST(FMatrixUtils, scaling_transforms_point)
  {
    using namespace DirectX;

    Vec3 p{1.f, 2.f, 3.f};
    Vec3 s{2.f, 3.f, 4.f};

    CMatrix m = createScalingMatrix(s);
    XMVECTOR sp = XMVector3TransformCoord(p.toSIMD(), m.native());

    XMFLOAT3 res{};
    XMStoreFloat3(&res, sp);
    EXPECT_NEAR(res.x, 2.f, 1e-5f);
    EXPECT_NEAR(res.y, 6.f, 1e-5f);
    EXPECT_NEAR(res.z, 12.f, 1e-5f);

    CMatrix expected{XMMatrixScaling(s.x(), s.y(), s.z())};
    EXPECT_TRUE(near_equal(m, expected));
  }

  TEST(FMatrixUtils, rotation_from_rotator_identity)
  {
    Rot r{};
    CMatrix m = createRotationMatrixFromRotator(r);
    EXPECT_TRUE(m.isIdentity());
  }

  TEST(FMatrixUtils, rotation_from_rotator_matches_directx)
  {
    using namespace DirectX;

    Rot r{};
    r.m_pitch = 30.f;
    r.m_yaw   = 45.f;
    r.m_roll  = 10.f;

    CMatrix m = createRotationMatrixFromRotator(r);

    float rp = XMConvertToRadians(r.m_pitch);
    float ry = XMConvertToRadians(r.m_yaw);
    float rr = XMConvertToRadians(r.m_roll);

    CMatrix expected{XMMatrixRotationRollPitchYaw(rp, ry, rr)};
    EXPECT_TRUE(near_equal(m, expected));
  }

  TEST(FMatrixUtils, rotation_from_quat_identity)
  {
    CMatrix m = createRotationMatrixFromQuat(Quat{});
    EXPECT_TRUE(m.isIdentity());
  }

  TEST(FMatrixUtils, look_at_equals_look_to_with_same_dir)
  {
    Vec3 eye{0.f, 0.f, -5.f};
    Vec3 dir{0.f, 0.f,  1.f};
    Vec3 up {0.f, 1.f,  0.f};

    CMatrix la = createLookAtMatrix(eye, dir, up);
    CMatrix lt = createLookToMatrix(eye, dir, up);
    EXPECT_TRUE(near_equal(la, lt));
  }

  TEST(FMatrixUtils, view_from_target_matches_directx)
  {
    using namespace DirectX;

    Vec3 eye{1.f, 2.f, 3.f};
    Vec3 target{4.f, 6.f, 9.f};
    Vec3 up{0.f, 1.f, 0.f};

    CMatrix m = createViewMatrixFromTarget(eye, target, up);
    CMatrix expected{XMMatrixLookAtLH(eye.toSIMD(), target.toSIMD(), up.toSIMD())};
    EXPECT_TRUE(near_equal(m, expected));
  }

  TEST(FMatrixUtils, perspective_fov_lh_matches_directx)
  {
    using namespace DirectX;

    float fovDeg = 60.f;
    float aspect = 16.f / 9.f;
    float zn = 0.1f;
    float zf = 1000.f;

    CMatrix m = createPerspectiveFovLH(fovDeg, aspect, zn, zf);
    CMatrix expected{XMMatrixPerspectiveFovLH(XMConvertToRadians(fovDeg), aspect, zn, zf)};
    EXPECT_TRUE(near_equal(m, expected));
  }

  TEST(FMatrixUtils, ortho_lh_matches_directx)
  {
    using namespace DirectX;

    float w = 1920.f;
    float h = 1080.f;
    float zn = 0.01f;
    float zf = 100.f;

    CMatrix m = createOrthoLH(w, h, zn, zf);
    CMatrix expected{XMMatrixOrthographicLH(w, h, zn, zf)};
    EXPECT_TRUE(near_equal(m, expected));
  }

  TEST(FMatrixUtils, rotation_axis_matches_directx)
  {
    using namespace DirectX;

    Vec3 axis{0.f, 1.f, 0.f};
    float angleDeg = 90.f;

    CMatrix m = createRotationAxis(axis, angleDeg);
    CMatrix expected{XMMatrixRotationAxis(axis.toSIMD(), XMConvertToRadians(angleDeg))};
    EXPECT_TRUE(near_equal(m, expected));
  }

  TEST(FMatrixUtils, world_trs_matches_world_and_affine)
  {
    using namespace DirectX;

    Vec3 s{2.f, 3.f, 4.f};
    Quat q{};
    Vec3 t{5.f, 6.f, 7.f};

    CMatrix m1 = createWorldMatrix(t, q, s);
    CMatrix m2 = createWorldMatrixTRS(t, q, s);

    EXPECT_TRUE(near_equal(m1, m2));

    CMatrix expected{XMMatrixAffineTransformation(s.toSIMD(), XMVectorZero(), q.toSIMD(), t.toSIMD())};
    EXPECT_TRUE(near_equal(m1, expected));
  }
}