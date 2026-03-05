export module Engine.Runtime.Gameplay.EcsScene;

import Engine.Runtime.Gameplay.Ecs.Archetype;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.World;

import <string_view>;

namespace gameplay
{
  // TODO: need generate
  using BaseArchetype = ecs::Archetype<ecs::PositionComp, ecs::RotationComp, ecs::VelocityComp, ecs::AngularVelocityComp, ecs::RenderComp>;
  
  using CameraArchetype = ecs::Archetype<ecs::PositionComp, ecs::RotationComp, ecs::VelocityComp, ecs::AngularVelocityComp,
                                         ecs::PerspectiveCameraComp>;

  // TODO: need generate
  using EcsWorldType = ecs::World<BaseArchetype, CameraArchetype>;

  using namespace std::literals;
  constexpr auto c_archName1  = "BaseArchetype"sv;
  constexpr auto c_cameraName = "CameraArchetype"sv;


  export class CEcsScene
  {
  public:
    CEcsScene();

  private:
    // TODO: need pass archetypes instead of names.
    EcsWorldType m_ecsWorld{c_archName1, c_cameraName};
  };
}