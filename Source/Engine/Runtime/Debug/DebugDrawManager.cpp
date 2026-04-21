module Engine.Runtime.Debug.DrawManager;

import <cmath>;
import <numbers>;
import <algorithm>;
import <utility>;
import <vector>;

namespace
{
  constexpr int32 c_sphereSegments = 32;

  core::SDebugLineRenderItem makeLine(Vec3 start, Vec3 end, core::CColor color, float thickness)
  {
    return core::SDebugLineRenderItem{
        .start = start,
        .thickness = thickness,
        .end = end,
        .color = color.packRGBA()};
  }

  void generateSphereLines(
      Vec3 center,
      float radius,
      core::CColor color,
      FVector<core::SDebugLineRenderItem>& out)
  {
    constexpr float step = 2.0f * std::numbers::pi_v<float> / static_cast<float>(c_sphereSegments);

    // XY ring (Z = 0)
    for (int32 i = 0; i < c_sphereSegments; ++i)
    {
      const float a0 = step * static_cast<float>(i);
      const float a1 = step * static_cast<float>(i + 1);

      Vec3 p0 = center + Vec3{std::cos(a0) * radius, std::sin(a0) * radius, 0.0f};
      Vec3 p1 = center + Vec3{std::cos(a1) * radius, std::sin(a1) * radius, 0.0f};
      out.push_back(makeLine(p0, p1, color, 1.0f));
    }

    // XZ ring (Y = 0)
    for (int32 i = 0; i < c_sphereSegments; ++i)
    {
      const float a0 = step * static_cast<float>(i);
      const float a1 = step * static_cast<float>(i + 1);

      Vec3 p0 = center + Vec3{std::cos(a0) * radius, 0.0f, std::sin(a0) * radius};
      Vec3 p1 = center + Vec3{std::cos(a1) * radius, 0.0f, std::sin(a1) * radius};
      out.push_back(makeLine(p0, p1, color, 1.0f));
    }

    // YZ ring (X = 0)
    for (int32 i = 0; i < c_sphereSegments; ++i)
    {
      const float a0 = step * static_cast<float>(i);
      const float a1 = step * static_cast<float>(i + 1);

      Vec3 p0 = center + Vec3{0.0f, std::cos(a0) * radius, std::sin(a0) * radius};
      Vec3 p1 = center + Vec3{0.0f, std::cos(a1) * radius, std::sin(a1) * radius};
      out.push_back(makeLine(p0, p1, color, 1.0f));
    }
  }

  void generateBoxLines(
      Vec3 center,
      Vec3 extent,
      core::CColor color,
      FVector<core::SDebugLineRenderItem>& out)
  {
    const Vec3 min = center - extent;
    const Vec3 max = center + extent;

    // 8 vertices
    const Vec3 v[8] = {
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

    for (const auto& e : edges)
      out.push_back(makeLine(v[e[0]], v[e[1]], color, 1.0f));
  }

  // Intersect three planes to find a point. Returns false if no valid intersection.
  bool intersectThreePlanes(
      const core::SFrustumPlane& p0,
      const core::SFrustumPlane& p1,
      const core::SFrustumPlane& p2,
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
      std::span<const core::SFrustumPlane, 6> planes,
      core::CColor color,
      FVector<core::SDebugLineRenderItem>& out)
  {
    // Plane indices: 0=Left, 1=Right, 2=Top, 3=Bottom, 4=Near, 5=Far
    // 8 corners are intersections of 3 planes each:
    //   Near-Top-Left,     Near-Top-Right,     Near-Bottom-Left,     Near-Bottom-Right
    //   Far-Top-Left,      Far-Top-Right,      Far-Bottom-Left,      Far-Bottom-Right
    constexpr size_t cornerPlanes[8][3] = {
        {4, 2, 0}, // near-top-left
        {4, 2, 1}, // near-top-right
        {4, 3, 0}, // near-bottom-left
        {4, 3, 1}, // near-bottom-right
        {5, 2, 0}, // far-top-left
        {5, 2, 1}, // far-top-right
        {5, 3, 0}, // far-bottom-left
        {5, 3, 1}, // far-bottom-right
    };

    Vec3 corners[8];
    for (size_t i = 0; i < 8; ++i)
    {
      if (!intersectThreePlanes(
          planes[cornerPlanes[i][0]],
          planes[cornerPlanes[i][1]],
          planes[cornerPlanes[i][2]],
          corners[i]))
        return; // Degenerate frustum, skip drawing
    }

    // 12 edges of the frustum
    constexpr int32 edges[12][2] = {
        // Near face
        {0, 1}, {1, 3}, {3, 2}, {2, 0},
        // Far face
        {4, 5}, {5, 7}, {7, 6}, {6, 4},
        // Connecting near to far
        {0, 4}, {1, 5}, {2, 6}, {3, 7},
    };

    for (const auto& e : edges)
      out.push_back(makeLine(corners[e[0]], corners[e[1]], color, 1.0f));
  }
}

void debug::CDebugDrawManager::drawLine(const Vec3& start, const Vec3& end, core::CColor color, float thickness)
{
  m_immediateLines.push_back(makeLine(start, end, color, thickness));
}

void debug::CDebugDrawManager::drawSphere(const Vec3& center, float radius, core::CColor color)
{
  generateSphereLines(center, radius, color, m_immediateLines);
}

void debug::CDebugDrawManager::drawBox(const Vec3& center, const Vec3& extent, core::CColor color)
{
  generateBoxLines(center, extent, color, m_immediateLines);
}

void debug::CDebugDrawManager::drawFrustum(std::span<const core::SFrustumPlane, 6> planes, core::CColor color)
{
  generateFrustumLines(planes, color, m_immediateLines);
}

void debug::CDebugDrawManager::drawLineTimed(const Vec3& start, const Vec3& end, core::CColor color, float duration, float thickness)
{
  m_timedLines.push_back({makeLine(start, end, color, thickness), duration});
}

void debug::CDebugDrawManager::drawSphereTimed(const Vec3& center, float radius, core::CColor color, float duration)
{
  FVector<core::SDebugLineRenderItem> tmp;
  generateSphereLines(center, radius, color, tmp);
  for (auto& line : tmp)
    m_timedLines.push_back({std::move(line), duration});
}

void debug::CDebugDrawManager::drawBoxTimed(const Vec3& center, const Vec3& extent, core::CColor color, float duration)
{
  FVector<core::SDebugLineRenderItem> tmp;
  generateBoxLines(center, extent, color, tmp);
  for (auto& line : tmp)
    m_timedLines.push_back({std::move(line), duration});
}

void debug::CDebugDrawManager::drawFrustumTimed(std::span<const core::SFrustumPlane, 6> planes, core::CColor color, float duration)
{
  FVector<core::SDebugLineRenderItem> tmp;
  generateFrustumLines(planes, color, tmp);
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

const FVector<core::SDebugLineRenderItem>& debug::CDebugDrawManager::debugRenderQueue() const
{
  return m_frameLines;
}