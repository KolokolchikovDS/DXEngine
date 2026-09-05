export module Engine.Runtime.Gameplay.Ecs.Archetypes;

import Engine.Runtime.Gameplay.Ecs.Archetype;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.World;


export namespace ecs
{
  export using BaseArchetype   = CArchetype<PositionComp, RotationComp, VelocityComp, AngularVelocityComp, RenderComp>;
  export using CameraArchetype = CArchetype<PositionComp, RotationComp, VelocityComp, AngularVelocityComp, PerspectiveCameraComp>;
  export using LightArchetype  = CArchetype<PositionComp, RotationComp, LightComp>;

  export using EcsWorldType = CWorld<BaseArchetype, CameraArchetype, LightArchetype>;
}