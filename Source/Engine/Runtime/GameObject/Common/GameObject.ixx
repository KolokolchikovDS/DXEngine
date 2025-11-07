export module Engine.Runtime.GameObject;
export import Engine.Runtime.GameObject.ComponentsExport;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Foundation.EntityIdGenerator;
import Engine.Foundation.Math;
import Engine.Runtime.Assets.MeshManager;
import <optional>;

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
      m_render = std::move(m_render);
    }

    void attachCameraComponent()
    {
      CPerspectiveCameraComponent cam{};
      m_camera = std::move(cam);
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
      return m_render.has_value();
    }
    
    template <typename TSelf>
    auto transformComponent(this TSelf&& self) noexcept
    {
      return self.m_transformComp.has_value() ? &self.m_transformComp.value() : nullptr;
    }

    template <typename TSelf>
    auto renderComponent(this TSelf&& self) noexcept
    {
      return self.m_renderComp.has_value() ? &self.m_renderComp.value() : nullptr;
    }

    template <typename TSelf>
   auto cameraComponent(this TSelf&& self) noexcept
    {
      return self.m_camera.has_value() ? &self.m_camera.value() : nullptr;
    }

  private:
    EntityId m_id;
    std::optional<CMovementComponent> m_transform;
    std::optional<CRenderComponent> m_render;
    std::optional<CPerspectiveCameraComponent> m_camera;
  };
}