module;
#include <Shared/SharedRenderTypes.h>
export module Engine.Runtime.Debug.DrawManager;

import Engine.Runtime.Debug.Primitives;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Color;

import <span>;


namespace debug
{
  export class CDebugDrawManager
  {
  public:
    void drawLine(const Vec3& start, const Vec3& end, core::CColor color, float thickness = 1.0f);
    void drawSphere(const Vec3& center, float radius, core::CColor color, float thickness = 1.0f);
    void drawBox(const Vec3& center, const Vec3& extent, core::CColor color, float thickness = 1.0f);
    void drawFrustum(std::span<const Vec4, 8> corners, core::CColor color, float thickness = 1.0f);
    
    void drawLineTimed(const Vec3& start, const Vec3& end, core::CColor color, float duration, float thickness = 1.0f);
    void drawSphereTimed(const Vec3& center, float radius, core::CColor color, float duration, float thickness = 1.0f);
    void drawBoxTimed(const Vec3& center, const Vec3& extent, core::CColor color, float duration, float thickness = 1.0f);
    void drawFrustumTimed(std::span<const Vec4, 8> corners, core::CColor color, float duration, float thickness = 1.0f);
    
    void update(float dt);
    
    const FVector<DebugLineRenderItem>& debugRenderQueue() const;
  
  private:
    struct TimedLine
    {
      DebugLineRenderItem item;
      float remainingTime;
    };
    
    FVector<DebugLineRenderItem> m_immediateLines;
    FVector<TimedLine> m_timedLines;
    FVector<DebugLineRenderItem> m_frameLines;
  };
}