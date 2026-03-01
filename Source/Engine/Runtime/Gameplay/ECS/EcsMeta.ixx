export module Engine.Runtime.Gameplay.Ecs.Meta;

import Engine.Runtime.Gameplay.Ecs.Archetype;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.World;

import <string_view>;

export namespace ecs
{
  // TODO: need generate
  using Archetype1      = Archetype<PositionComp, VelocityComp, RenderComp>;
  using Archetype2      = Archetype<PositionComp, VelocityComp, RenderComp, HealthComp>;
  using Archetype3      = Archetype<PositionComp, VelocityComp>;
  using CameraArchetype = Archetype<PositionComp, VelocityComp, CameraComp>;


  using WorldType = World<Archetype1, Archetype2, Archetype3, CameraArchetype>;

  using namespace std::literals;
  constexpr std::string_view Name1 = "Archetype1"sv;
  constexpr std::string_view Name2 = "Archetype2"sv;
  constexpr std::string_view Name3 = "Archetype3"sv;
  constexpr std::string_view Name4 = "CameraArchetype"sv;

  // TODO: need pass archetypes instead of names.
  ecs::WorldType world{Name1, Name2, Name3, Name4};
}