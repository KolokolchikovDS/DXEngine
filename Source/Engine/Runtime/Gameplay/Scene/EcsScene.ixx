export module Engine.Runtime.Gameplay.EcsScene;

import Engine.Runtime.Gameplay.Ecs.Archetype;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.World;

import <string_view>;

namespace  gameplay
{
  // TODO: need generate
  using Archetype1      = ecs::Archetype<ecs::PositionComp,ecs::VelocityComp, ecs::RenderComp>;
  using Archetype2      = ecs::Archetype<ecs::PositionComp,ecs::VelocityComp, ecs::RenderComp, ecs::HealthComp>;
  using Archetype3      = ecs::Archetype<ecs::PositionComp,ecs::VelocityComp>;
  using CameraArchetype = ecs::Archetype<ecs::PositionComp,ecs::VelocityComp, ecs::PerspectiveCameraComp>;


  using WorldType = ecs::World<Archetype1, Archetype2, Archetype3, CameraArchetype>;

  using namespace std::literals;
  constexpr auto c_archName1 = "Archetype1"sv;
  constexpr auto c_archName2 = "Archetype2"sv;
  constexpr auto c_archName3 = "Archetype3"sv;
  constexpr auto c_archName4 = "CameraArchetype"sv;

  
  export class CEcsScene
  {
  public:
    CEcsScene() = default;


  private:
    // TODO: need pass archetypes instead of names.
    WorldType m_world{c_archName1, c_archName2, c_archName3, c_archName4};
  };
}