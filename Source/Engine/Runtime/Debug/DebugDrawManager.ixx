export module Engine.Runtime.Debug.DrawManager;

import Engine.Runtime.Debug.Primitives;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Color;

import <utility>;
import <span>;


namespace debug
{
  export class CDebugDrawManager
  {
  public:
    // void drawLine(Vec3 start, Vec3 end, core::CColor color, float thickness = 1.0f)
    // {
    // }
    //
    // void drawSphere(Vec3 center, float radius, core::CColor color)
    // {
    // }
    //
    // void drawBox(Vec3 center, Vec3 extend, core::CColor color)
    // {
    // }
    //
    // void drawLineTimed(Vec3 start, Vec3 end, core::CColor color, float duration, float thickness = 1.0f)
    // {
    // }
    //
    // void drawSphereTimed(Vec3 center, float radius, core::CColor color, float duration)
    // {
    // }
    //
    // void drawBoxTimed(Vec3 center, Vec3 extend, core::CColor color, float duration)
    // {
    // }
    //
    // void update(float dt)
    // {
    // }

    const FVector<core::SDebugLineRenderItem>& debugRenderQueue() const
    {
      return m_frameLines; // TODO: need add timed lines.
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