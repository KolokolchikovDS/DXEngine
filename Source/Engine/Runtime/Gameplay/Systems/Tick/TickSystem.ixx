export module Engine.Runtime.Gameplay.Systems.Tick;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.ObjectId;

import <functional>;

namespace gameplay
{
  export class CTickSystem
  {
  public:
    CTickSystem() = default;

    CTickSystem(const CTickSystem&)                = delete;
    CTickSystem& operator=(const CTickSystem&)     = delete;
    CTickSystem(CTickSystem&&) noexcept            = delete;
    CTickSystem& operator=(CTickSystem&&) noexcept = delete;

    void attachTick(core::CObjectId id, TickFunction func)
    {
      m_objectTicks.emplace(id, std::move(func));
    }

    void detachTick(core::CObjectId id)
    {
      m_objectTicks.erase(id);
    }

    void update(float dt)
    {
      for (auto& [_, tickFunc] : m_objectTicks)
        std::invoke(tickFunc, dt);
    }

  private:
    FHashFlatMap<core::CObjectId, TickFunction> m_objectTicks;
  };
}