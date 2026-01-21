export module Engine.Runtime.Debug.Primitives;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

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

  private:
    float m_lifetime{};
    float m_currentLifetime{};
  };

  export class CDebugLine : public CDebugPrimitive
  {
  public:
    CDebugLine(Vec3 start, Vec3 end ) {}
  private:
    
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