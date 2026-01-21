export module Engine.Runtime.Debug.Draw;

import Engine.Runtime.Debug.Primitives;

import Engine.Foundation.CoreTypes;

import <utility>;

namespace debug
{
  export class CDebugDraw
  {
  public:
    CDebugDraw() { m_lines.reserve(256); }

    void update(float dt)
    {
      for (auto& p : m_lines)
        p.update(dt);
    }

    void addLine(CDebugLine line) { m_lines.push_back(std::move(line)); }


    
    bool haveLinesToRender() const noexcept { return !m_lines.empty(); }

  private:
    FVector<CDebugLine> m_lines;
  };
}