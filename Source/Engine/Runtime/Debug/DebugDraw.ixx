export module Engine.Runtime.Debug.Draw;

import Engine.Foundation.CoreTypes;


namespace debug
{
  
  export class CDebugDraw
  {
  public:
    CDebugDraw() { m_primitives.reserve(2048); }

    void update(float dt)
    {
      for (auto& p : m_primitives)
        p.update(dt);
    }

  private:
    
  };
}