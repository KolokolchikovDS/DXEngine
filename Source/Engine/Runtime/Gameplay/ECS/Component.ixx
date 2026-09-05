module;
#include <string_view>
#include <Shared/EngineSettings.h>
export module Engine.Runtime.Gameplay.Ecs.Component;

import Engine.Foundation.CoreTypes;
import Engine.Runtime.Gameplay.Ecs.TypeTraits;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.IdsExport;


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
    Vec3 scale{1.0f, 1.0f, 1.0f};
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

  struct alignas(16) PerspectiveCameraComp
  {
    float zNear          = CAMERA_Z_NEAR;
    float zFar           = CAMERA_Z_FAR;
    float verticalFov    = CAMERA_FOV_DEGREES;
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