module;
#include "Vector.h"
#include <limits>
export module Engine.Foundation.Bounds;

import Engine.Foundation.CoreTypes;

namespace core
{
  export math::CVector<float, 4> boundsFromSpheres(const FVector<math::CVector<float, 4>>& spheres, size_t first, size_t count)
  {
    math::CVector<float, 3> minCorner{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
    math::CVector<float, 3> maxCorner{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};
    for (size_t idx = first; idx < first + count; ++idx)
    {
      const auto& sphere = spheres[idx];
      const auto center  = math::CVector<float, 3>{sphere.x(), sphere.y(), sphere.z()};
      const auto radius  = math::CVector<float, 3>{sphere.w(), sphere.w(), sphere.w()};
      minCorner = math::CVector<float, 3>{std::min(minCorner.x(), center.x() - radius.x()),
                                          std::min(minCorner.y(), center.y() - radius.y()),
                                          std::min(minCorner.z(), center.z() - radius.z())};
      maxCorner = math::CVector<float, 3>{std::max(maxCorner.x(), center.x() + radius.x()),
                                          std::max(maxCorner.y(), center.y() + radius.y()),
                                          std::max(maxCorner.z(), center.z() + radius.z())};
    }
    const auto center = (minCorner + maxCorner) * 0.5f;
    return math::CVector<float, 4>{center.x(), center.y(), center.z(), maxCorner.distance(center)};
  }

  export math::CVector<float, 4> boundsFromSpheres(const FVector<math::CVector<float, 4>>& spheres)
  {
    return boundsFromSpheres(spheres, 0, spheres.size());
  }

  export math::CVector<float, 4> boundsFromPoints(const FVector<math::CVector<float, 3>>& points)
  {
    math::CVector<float, 3> center;
    for (const auto& point : points)
      center += point;
    center /= static_cast<float>(points.size());

    float radius = 0.0f;
    for (const auto& point : points)
      radius = std::max(radius, center.distance(point));

    return math::CVector<float, 4>{center.x(), center.y(), center.z(), radius};
  }
}