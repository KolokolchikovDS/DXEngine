export module Engine.Runtime.Debug.Draw;

import Engine.Runtime.Debug.Primitives;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;

import <utility>;
import <span>;


namespace debug
{
  class CDebugDrawManager
  {
  public:
    void line(Vec3 from, Vec3 to, uint32 color, float thickness = 1.0f)
    {
    }

    void sphere(Vec3 center, float radius, uint32 color)
    {
    }

    void box(Vec3 min, Vec3 max, uint32 color)
    {
    }

    void lineTimed(Vec3 from, Vec3 to, uint32 color, float duration, float thickness = 1.0f)
    {
    }

    void sphereTimed(Vec3 center, float radius, uint32 color, float duration)
    {
    }

    void tick(float dt)
    {
    }

    std::span<const core::SDebugLineRenderItem> lines() const
    {
      return m_frameLines;
    }

  private:
    FVector<core::SDebugLineRenderItem> m_immediateLines;

    struct TimedLine
    {
      core::SDebugLineRenderItem item;
      float remainingTime;
    };

    FVector<TimedLine> m_timedLines;

    FVector<core::SDebugLineRenderItem> m_frameLines;
  };
}