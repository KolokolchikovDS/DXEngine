module;
#include <string_view>
export module Engine.Runtime.Gameplay.Ecs.Component;

import Engine.Foundation.CoreTypes;
import Engine.Runtime.Gameplay.Ecs.TypeTraits;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.GpuMeshId;


export namespace ecs
{
  // TODO: NEED GENERATE
  struct alignas(16) PositionComp
  {
    Vec3 position{};
  };

  struct alignas(16) RotationComp
  {
    Quat rotation{};
  };

  struct alignas(16) VelocityComp
  {
    Vec3 velocity{};
  };

  struct alignas(16) AngularVelocityComp
  {
    Rot angularVelocity{};
  };
  
  struct alignas(16) RenderComp
  {
    Vec4 sphere{};
    core::CGpuMeshId meshId{};
    int32 materialId{};
    float scale = 1.0f;
  };

  struct alignas(16) LightComp
  {
    int32 type = 0;
    Vec3 color{1.0f, 1.0f, 1.0f};
    float intensity = 1.0f;
    float range = 0.0f;
    float innerConeAngle = 0.0f;
    float outerConeAngle = 0.0f;
  };

  struct alignas(16) HealthComp
  {
    float hp{};
  };

  // TODO: need use setting by default
  struct alignas(16) PerspectiveCameraComp
  {
    float zNear          = 1.0f;
    float zFar           = 10000.0f;
    float verticalFov    = 60.0f;
    float viewportAspect = 3.0f / 4.0f;
  };
  

  // TODO: NEED GENERATE
#define ECS_COMPONENT(Type)                                                                                                                                  \
template <>                                                                                                                                                  \
struct ecs::is_component<Type> : std::true_type                                                                                                              \
{                                                                                                                                                            \
};

  // TODO: NEED GENERATE
  ECS_COMPONENT(PositionComp)

  ECS_COMPONENT(RotationComp)

  ECS_COMPONENT(VelocityComp)

  ECS_COMPONENT(AngularVelocityComp)

  ECS_COMPONENT(RenderComp)

  ECS_COMPONENT(LightComp)

  ECS_COMPONENT(HealthComp)

  ECS_COMPONENT(PerspectiveCameraComp)
}