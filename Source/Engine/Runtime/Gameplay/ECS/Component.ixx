export module Engine.Runtime.Gameplay.Ecs.Component;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Runtime.Gameplay.Ecs.TypeTraits;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;

import <type_traits>;
import <format>;
import <ostream>;
import <utility>;
import <string_view>;

export namespace ecs
{
  // TODO: NEED GENERATE
  struct PositionComp
  {
    float x{};
    float y{};
    float z{};
  };

  struct RotationComp
  {
    float p{};
    float y{};
    float r{};
  };
  
  struct VelocityComp
  {
    float x{};
    float y{};
    float z{};
  };

  struct RenderComp
  {
    core::SBoundingSphere sphere;
    int32 meshId{};
    int32 materialId{};
  };

  struct HealthComp
  {
    float hp{};
  };

  struct CameraComp
  {
    float x{};
    float y{};
    float z{};
    float radius{};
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

  ECS_COMPONENT(RenderComp)

  ECS_COMPONENT(HealthComp)

  ECS_COMPONENT(CameraComp)

  // TODO: NEED GENERATE
  using namespace std::literals;
  constexpr auto FMT_POS_COMP = "Position Component: {{X: {} Y: {} Z: {}}}; "sv;
  constexpr auto FMT_ROT_COMP = "Rotation Component: {{Pitch: {} Yaw:{} Roll:{}}}; "sv;
  constexpr auto FMT_VEL_COMP = "Velocity Component: {{X: {} Y:{} Z:{}}}; "sv;
  constexpr auto FMT_RND_COMP = "Render Component: {{MeshId: {} MaterialID:{}}}; "sv;
  constexpr auto FMT_HP_COMP  = "Health Component: {{HP:{}}}; "sv;
  constexpr auto FMT_CAM_COMP = "Camera Component: {{X:{} Y:{} Z:{} R:{}}}; "sv;


  // TODO: NEED GENERATE
  std::ostream& operator<<(std::ostream& os, const PositionComp& c)
  {
    utils::formatToStream(os, FMT_POS_COMP, c.x, c.y, c.z);
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const RotationComp& c)
  {
    utils::formatToStream(os, FMT_ROT_COMP, c.p, c.y, c.r);
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const VelocityComp& c)
  {
    utils::formatToStream(os, FMT_VEL_COMP, c.x, c.y, c.z);
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const RenderComp& c)
  {
    utils::formatToStream(os, FMT_RND_COMP, c.meshId, c.materialId);
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const HealthComp& c)
  {
    utils::formatToStream(os, FMT_HP_COMP, c.hp);
    return os;
  }

  std::ostream& operator<<(std::ostream& os, const CameraComp& c)
  {
    utils::formatToStream(os, FMT_CAM_COMP, c.x, c.y, c.z, c.radius);
    return os;
  }

  FString toString(const PositionComp& c)
  {
    return utils::formatToFstring(FMT_POS_COMP, c.x, c.y, c.z);
  }

  FString toString(const RotationComp& c)
  {
    return utils::formatToFstring(FMT_ROT_COMP, c.p, c.y, c.r);
  }

  FString toString(const VelocityComp& c)
  {
    return utils::formatToFstring(FMT_VEL_COMP, c.x, c.y, c.z);
  }

  FString toString(const RenderComp& c)
  {
    return utils::formatToFstring(FMT_RND_COMP, c.meshId, c.materialId);
  }

  FString toString(const HealthComp& c)
  {
    return utils::formatToFstring(FMT_HP_COMP, c.hp);
  }

  FString toString(const CameraComp& c)
  {
    return utils::formatToFstring(FMT_CAM_COMP, c.x, c.y, c.z, c.radius);
  }
}