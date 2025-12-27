export module Engine.Runtime.GameObject.TickComponent;

import Engine.Runtime.Gameplay.Systems.Tick;

import Engine.Foundation.ObjectId;
import Engine.Foundation.CoreTypes;

import <cassert>;
import <functional>;

namespace gameplay
{


  export class CTickComponent
  {
  public:
    CTickComponent(core::CObjectId ownerId, gameplay::CTickSystem* tickSystem, TickFunction func)
      : m_ownerId{ownerId},
        m_tickSystem{tickSystem}
    {
      assert(tickSystem);
      m_tickSystem->attachTick(m_ownerId, std::move(func));
    }

    CTickComponent(const CTickComponent&)            = delete;
    CTickComponent& operator=(const CTickComponent&) = delete;

    CTickComponent(CTickComponent&& rhs) noexcept
      : m_ownerId{std::exchange(rhs.m_ownerId, core::CObjectId::invalid())},
        m_tickSystem{std::exchange(rhs.m_tickSystem, nullptr)}
    {
    }

    CTickComponent& operator=(CTickComponent&& rhs) noexcept
    {
      if (this == &rhs)
        return *this;

      if (isValid())
      {
        m_tickSystem->detachTick(m_ownerId);
        m_ownerId    = std::exchange(rhs.m_ownerId, core::CObjectId::invalid());
        m_tickSystem = std::exchange(rhs.m_tickSystem, nullptr);
      }
      return *this;
    }

    ~CTickComponent()
    {
      if (isValid())
        m_tickSystem->detachTick(m_ownerId);
    }

  private:
    bool isValid() const noexcept { return m_ownerId != core::CObjectId::invalid() && m_tickSystem != nullptr; }

    core::CObjectId m_ownerId = core::CObjectId::invalid();
    gameplay::CTickSystem* m_tickSystem;
  };
}