export module Engine.Runtime.Debug.Primitives;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Color;

namespace debug
{
  class CDebugPrimitive
  {
  public:
    CDebugPrimitive()
    {
    }

    void update(float dt) noexcept
    {
      m_currentLifetime += dt;
    }

    bool isLifeTimeOver() const noexcept { return m_currentLifetime >= m_lifetime; }

  protected:
    float m_lifetime{};
    float m_currentLifetime{};
  };

  export class CDebugLine : public CDebugPrimitive
  {
  public:
    Vec3 m_start;
    Vec3 m_end;
    core::CColor m_color;
    float m_thickness;


    CDebugLine(Vec3 start, Vec3 end, core::CColor color, float thickness = 1.0f, float lifeTime = -1.0f)
      : m_start{start},
        m_end(end),
        m_color{color},
        m_thickness(thickness)
    {
      m_lifetime = lifeTime;
    }
  };

  export class CDebugCube : public CDebugPrimitive
  {
  public:

  private:
  };

  export class CDebugSphere : public CDebugPrimitive
  {
  public:

  private:
  };

  export class CDebugPlane : public CDebugPrimitive
  {
  public:

  private:
  };
}