module;
#include <Shared/SharedRenderTypes.h>
#include <cmath>
#include <numbers>
#include <utility>
#include <vector>
module Engine.Runtime.Debug.DrawManager;


namespace
{
  constexpr int32 c_sphereSegments = 32;

  DebugLineRenderItem makeLine(Vec3 start, Vec3 end, core::CColor color, float thickness)
  {
    return DebugLineRenderItem{
        .start = start,
        .thickness = thickness,
        .end = end,
        .color = color.packRGBA()};
  }

  void generateSphereLines(
      Vec3 center,
      float radius,
      core::CColor color,
      FVector<DebugLineRenderItem>& out,
      float thickness)
  {
    constexpr float step = 2.0f * std::numbers::pi_v<float> / static_cast<float>(c_sphereSegments);

    // XY ring (Z = 0)
    for (int32 index = 0; index < c_sphereSegments; ++index)
    {
      const float a0 = step * static_cast<float>(index);
      const float a1 = step * static_cast<float>(index + 1);

      Vec3 p0 = center + Vec3{std::cos(a0) * radius, std::sin(a0) * radius, 0.0f};
      Vec3 p1 = center + Vec3{std::cos(a1) * radius, std::sin(a1) * radius, 0.0f};
      out.push_back(makeLine(p0, p1, color, thickness));
    }

    // XZ ring (Y = 0)
    for (int32 index = 0; index < c_sphereSegments; ++index)
    {
      const float a0 = step * static_cast<float>(index);
      const float a1 = step * static_cast<float>(index + 1);

      Vec3 p0 = center + Vec3{std::cos(a0) * radius, 0.0f, std::sin(a0) * radius};
      Vec3 p1 = center + Vec3{std::cos(a1) * radius, 0.0f, std::sin(a1) * radius};
      out.push_back(makeLine(p0, p1, color, thickness));
    }

    // YZ ring (X = 0)
    for (int32 index = 0; index < c_sphereSegments; ++index)
    {
      const float a0 = step * static_cast<float>(index);
      const float a1 = step * static_cast<float>(index + 1);

      Vec3 p0 = center + Vec3{0.0f, std::cos(a0) * radius, std::sin(a0) * radius};
      Vec3 p1 = center + Vec3{0.0f, std::cos(a1) * radius, std::sin(a1) * radius};
      out.push_back(makeLine(p0, p1, color, thickness));
    }
  }

  void generateBoxLines(
      Vec3 center,
      Vec3 extent,
      core::CColor color,
      FVector<DebugLineRenderItem>& out,
      float thickness)
  {
    const Vec3 min = center - extent;
    const Vec3 max = center + extent;

    // 8 vertices
    const Vec3 corners[8] = {
        Vec3{min.x(), min.y(), min.z()}, // 0: ---
        Vec3{max.x(), min.y(), min.z()}, // 1: +--
        Vec3{max.x(), max.y(), min.z()}, // 2: ++-
        Vec3{min.x(), max.y(), min.z()}, // 3: -+-
        Vec3{min.x(), min.y(), max.z()}, // 4: --+
        Vec3{max.x(), min.y(), max.z()}, // 5: +-+
        Vec3{max.x(), max.y(), max.z()}, // 6: +++
        Vec3{min.x(), max.y(), max.z()}, // 7: -++
    };

    // 12 edges
    constexpr int32 edges[12][2] = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0}, // front face
        {4, 5}, {5, 6}, {6, 7}, {7, 4}, // back face
        {0, 4}, {1, 5}, {2, 6}, {3, 7}, // connecting edges
    };

    for (const auto& edge : edges)
      out.push_back(makeLine(corners[edge[0]], corners[edge[1]], color, thickness));
  }

  // Intersect three planes to find a point. Returns false if no valid intersection.
  bool intersectThreePlanes(
      const FrustumPlane& p0,
      const FrustumPlane& p1,
      const FrustumPlane& p2,
      Vec3& outPoint)
  {
    // Each plane: dot(normal, X - position) = 0  =>  dot(normal, X) = dot(normal, position) = d
    const float d0 = p0.normal.dot(p0.position);
    const float d1 = p1.normal.dot(p1.position);
    const float d2 = p2.normal.dot(p2.position);

    const Vec3 cross12 = p1.normal.cross(p2.normal);
    const float denom  = p0.normal.dot(cross12);

    if (std::abs(denom) < 1e-6f)
      return false;

    const Vec3 cross20 = p2.normal.cross(p0.normal);
    const Vec3 cross01 = p0.normal.cross(p1.normal);

    outPoint = (cross12 * d0 + cross20 * d1 + cross01 * d2) / denom;
    return true;
  }

  void generateFrustumLines(
      std::span<const Vec4, 8> corners,
      core::CColor color,
      FVector<DebugLineRenderItem>& out,
      float thickness)
  {
    constexpr size_t edges[12][2] = {
      // Near face 
      {0, 1}, {1, 2}, {2, 3}, {3, 0},
      // Far face 
      {4, 5}, {5, 6}, {6, 7}, {7, 4},
      // Connecting near to far
      {0, 4}, {1, 5}, {2, 6}, {3, 7},
  };

    for (const auto& edge : edges)
    {
      const auto& c0 = corners[edge[0]];
      const auto& c1 = corners[edge[1]];
      out.push_back(makeLine(Vec3{c0.x(), c0.y(), c0.z()}, Vec3{c1.x(), c1.y(), c1.z()}, color, thickness));
    }
  }
}

void debug::CDebugDrawManager::drawLine(const Vec3& start, const Vec3& end, core::CColor color, float thickness)
{
  m_immediateLines.push_back(makeLine(start, end, color, thickness));
}

void debug::CDebugDrawManager::drawSphere(const Vec3& center, float radius, core::CColor color, float thickness)
{
  generateSphereLines(center, radius, color, m_immediateLines, thickness);
}

void debug::CDebugDrawManager::drawBox(const Vec3& center, const Vec3& extent, core::CColor color, float thickness)
{
  generateBoxLines(center, extent, color, m_immediateLines, thickness);
}

void debug::CDebugDrawManager::drawFrustum(std::span<const Vec4, 8> corners, core::CColor color, float thickness)
{
  generateFrustumLines(corners, color, m_immediateLines, thickness);
}

void debug::CDebugDrawManager::drawLineTimed(const Vec3& start, const Vec3& end, core::CColor color, float duration, float thickness)
{
  m_timedLines.push_back({makeLine(start, end, color, thickness), duration});
}

void debug::CDebugDrawManager::drawSphereTimed(const Vec3& center, float radius, core::CColor color, float duration, float thickness)
{
  FVector<DebugLineRenderItem> tmp;
  generateSphereLines(center, radius, color, tmp, thickness);
  for (auto& line : tmp)
    m_timedLines.push_back({std::move(line), duration});
}

void debug::CDebugDrawManager::drawBoxTimed(const Vec3& center, const Vec3& extent, core::CColor color, float duration, float thickness)
{
  FVector<DebugLineRenderItem> tmp;
  generateBoxLines(center, extent, color, tmp, thickness);
  for (auto& line : tmp)
    m_timedLines.push_back({std::move(line), duration});
}

void debug::CDebugDrawManager::drawFrustumTimed(
    std::span<const Vec4, 8> corners,
    core::CColor color,
    float duration,
    float thickness)
{
  FVector<DebugLineRenderItem> tmp;
  generateFrustumLines(corners, color, tmp, thickness);
  for (auto& line : tmp)
    m_timedLines.push_back({std::move(line), duration});
}

void debug::CDebugDrawManager::update(float dt)
{
  // Decrement timed lines and remove expired
  for (auto& timed : m_timedLines)
    timed.remainingTime -= dt;

  std::erase_if(m_timedLines, [](const TimedLine& t) { return t.remainingTime <= 0.0f; });

  // Build frame queue: immediate + alive timed
  m_frameLines.clear();
  m_frameLines.reserve(m_immediateLines.size() + m_timedLines.size());

  for (const auto& line : m_immediateLines)
    m_frameLines.push_back(line);

  for (const auto& timed : m_timedLines)
    m_frameLines.push_back(timed.item);

  m_immediateLines.clear();
}

const FVector<DebugLineRenderItem>& debug::CDebugDrawManager::debugRenderQueue() const
{
  return m_frameLines;
}