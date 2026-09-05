module;
#include "Vector.h"
#include "Matrix.h"
#include "Quat.h"
#include "Rotator.h"
#include "Helper.h"

export module Engine.Foundation.Math;
export import Engine.Foundation.QuatUtils;
export import Engine.Foundation.VectorUtils;
export import Engine.Foundation.Transform;
export import Engine.Foundation.MatrixUtils;
export import Engine.Foundation.Bounds;

import Engine.Foundation.CoreTypes;

export using Vec2     = math::CVector<float, 2>;
export using Vec3     = math::CVector<float, 3>;
export using Vec4     = math::CVector<float, 4>;
export using Vec2D    = math::CVector<double, 2>;
export using Vec3D    = math::CVector<double, 3>;
export using Vec4D    = math::CVector<double, 4>;
export using Vec2I    = math::CVector<int32, 2>;
export using Vec3I    = math::CVector<int32, 3>;
export using Vec4I    = math::CVector<int32, 4>;
export using Vec2I16  = math::CVector<int16, 2>;
export using Vec3I16  = math::CVector<int16, 3>;
export using Vec4I16  = math::CVector<int16, 4>;
export using Vec2I8   = math::CVector<int8, 2>;
export using Vec3I8   = math::CVector<int8, 3>;
export using Vec4I8   = math::CVector<int8, 4>;
export using Vec2UI   = math::CVector<uint32, 2>;
export using Vec3UI   = math::CVector<uint32, 3>;
export using Vec4UI   = math::CVector<uint32, 4>;
export using Vec2UI16 = math::CVector<uint16, 2>;
export using Vec3UI16 = math::CVector<uint16, 3>;
export using Vec4UI16 = math::CVector<uint16, 4>;
export using Vec2UI8  = math::CVector<uint8, 2>;
export using Vec3UI8  = math::CVector<uint8, 3>;
export using Vec4UI8  = math::CVector<uint8, 4>;

export using Matrix = math::CMatrix;

export using Quat  = math::CQuaternion<float>;
export using QuatD = math::CQuaternion<double>;

export using Rot  = math::CRotator<float>;
export using RotD = math::CRotator<double>;