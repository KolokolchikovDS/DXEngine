export module Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Foundation.RenderTypes;

import Engine.Runtime.Gameplay.Ecs.Archetype;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.World;
import Engine.Runtime.Gameplay.Ecs.Entity;

import Engine.Runtime.Input.System;

import <string_view>;

namespace ecs
{
  // TODO: need generate
  export using BaseArchetype   = Archetype<PositionComp, RotationComp, VelocityComp, AngularVelocityComp, RenderComp>;
  export using CameraArchetype = Archetype<PositionComp, RotationComp, VelocityComp, AngularVelocityComp, PerspectiveCameraComp>;

  // TODO: need generate
  using EcsWorldType = World<BaseArchetype, CameraArchetype>;

  using namespace std::literals;
  constexpr auto c_archName1  = "BaseArchetype"sv;
  constexpr auto c_cameraName = "CameraArchetype"sv;

  constexpr auto c_defaultRenderQueueSize = 10 * 1024;

  export class CScene
  {
  public:
    explicit CScene(const input::CInputSystem& input)
      : m_input{input}
    {
      m_renderQueue.matrices.reserve(c_defaultRenderQueueSize);
      m_renderQueue.items.reserve(c_defaultRenderQueueSize);
    }

    void update(float dt) noexcept
    {
      updateMainCameraMovement(dt);
      updateMovement(dt);
      updateRenderQueue();
    }

    size_t entityCount() const noexcept { return m_ecsWorld.entityCount(); }

    EcsWorldType& world() noexcept { return m_ecsWorld; }
    const EcsWorldType& world() const noexcept { return m_ecsWorld; }
    
    core::SCpuFrameConstants frameConstants(core::SWindowDimensions window) const;

    void setMainCamera(EntityId id) noexcept { m_mainCamera = id; }

    const core::RenderQueue& renderQueue() const noexcept
    {
      return m_renderQueue;
    }
    
  private:
    void updateMainCameraMovement(float dt);
    void updateMovement(float dt);
    void updateRenderQueue();
    
    // TODO: need pass archetypes instead of names.
    EcsWorldType m_ecsWorld{c_archName1, c_cameraName};
    EntityId m_mainCamera{};
    const input::CInputSystem& m_input;

    core::RenderQueue m_renderQueue; 
  };
}