module;
#include <ostream>
#include <string_view>
export module Engine.Runtime.Gameplay.Ecs.Component;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Runtime.Gameplay.Ecs.TypeTraits;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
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

  // TODO: NEED GENERATE
  using namespace std::literals;
  constexpr auto FMT_POS_COMP = "Position Component: {{X: {} Y: {} Z: {}}}; "sv;
  constexpr auto FMT_ROT_COMP = "Rotation Component: {{Pitch: {} Yaw:{} Roll:{}}}; "sv;
  constexpr auto FMT_VEL_COMP = "Velocity Component: {{X: {} Y:{} Z:{}}}; "sv;
  constexpr auto FMT_RND_COMP = "Render Component: {{MeshId: {} MaterialID:{}}}; "sv;
  constexpr auto FMT_HP_COMP  = "Health Component: {{HP:{}}}; "sv;
  constexpr auto FMT_CAM_COMP = "Camera Component: {{X:{} Y:{} Z:{} R:{}}}; "sv;


  // TODO: NEED GENERATE
  std::ostream& operator<<(std::ostream& os, const PositionComp& )
  {
   // utils::formatToStream(os, FMT_POS_COMP, c.position.x(), c.position.y(), c.position.z());
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const RotationComp& )
  {
   // utils::formatToStream(os, FMT_ROT_COMP, c.rotation.x(), c.rotation.y(), c.rotation.z(), c.rotation.w());
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const VelocityComp& )
  {
    //utils::formatToStream(os, FMT_VEL_COMP, c.velocity.x(), c.velocity.y(), c.velocity.z());
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const RenderComp& )
  {
    //utils::formatToStream(os, FMT_RND_COMP, c.meshId, c.materialId);
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const HealthComp& )
  {
    //utils::formatToStream(os, FMT_HP_COMP, c.hp);
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const PerspectiveCameraComp& )
  {
    //utils::formatToStream(os, FMT_CAM_COMP, c.x, c.y, c.z, c.radius);
    return os;
  }

  FString toString(const PositionComp& )
  {
    return{}; // utils::formatToFstring(FMT_POS_COMP, c.position.x(), c.position.y(), c.position.z());
  }

  FString toString(const RotationComp& )
  {
    return {}; // utils::formatToFstring(FMT_ROT_COMP, c.p, c.y, c.r);
  }

  FString toString(const VelocityComp& )
  {
    return {}; // utils::formatToFstring(FMT_VEL_COMP, c.velocity.x(), c.velocity.y(), c.velocity.z());
  }

  FString toString(const RenderComp& )
  {
    return {}; // utils::formatToFstring(FMT_RND_COMP, c.meshId, c.materialId);
  }

  FString toString(const HealthComp& )
  {
    return {};// utils::formatToFstring(FMT_HP_COMP, c.hp);
  }

  FString toString(const PerspectiveCameraComp& )
  {
    return {}; // utils::formatToFstring(FMT_CAM_COMP, c.x, c.y, c.z, c.radius);
  }
}