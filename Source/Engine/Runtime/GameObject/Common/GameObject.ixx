module;
#include <optional>
export module Engine.Runtime.GameObject;
export import Engine.Runtime.GameObject.ComponentsExport;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Foundation.EntityIdGenerator;
import Engine.Foundation.Math;
import Engine.Runtime.Assets.MeshManager;


namespace object
{
  export class CGameObject
  {
  public:
    explicit CGameObject()
      : m_id{generateEntityId()}
    {
    }

    EntityId id() const noexcept { return m_id; }

    void attachTransformComponent(
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one())
    {
      CMovementComponent comp{m_id, pos, rot, scale};
      m_transform = std::move(comp);
    }

    void attachRenderComponent(const asset::CMeshHandle& mesh)
    {
      CRenderComponent ren{m_id, mesh};
      m_render = std::move(ren);
    }

    void attachCameraComponent()
    {
      // CCameraComponent cam{};
      // m_camera = std::move(cam);
    }

    bool haveTransformComponent() const noexcept
    {
      return m_transform.has_value();
    }

    bool haveRenderComponent() const noexcept
    {
      return m_render.has_value();
    }

    bool haveCameraComponent() const noexcept
    {
      return m_camera.has_value();
    }

  private:
    std::optional<CRenderComponent> m_render;
    std::optional<CMovementComponent> m_transform;
    std::optional<CCameraComponent> m_camera;
    EntityId m_id;
  };
}