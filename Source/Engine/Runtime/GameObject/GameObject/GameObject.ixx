module;
#include <optional>
export module Engine.Runtime.GameObject;
export import Engine.Runtime.GameObject.ComponentsExport;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Foundation.EntityIdGenerator;
import Engine.Foundation.Math;
import Engine.Runtime.Assets.MeshManager;
import :ComponentContainer;

namespace object
{
  export class CGameObject
  {
  public:
    explicit CGameObject(sys::CSystemsManager& manager)
      : m_id{generateEntityId()},
        m_components{m_id, manager}
    {
    }

    EntityId id() const noexcept { return m_id; }

    void createMovementComponent(
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one())
    {
      m_components.createMovementComponent(m_id, pos, rot, scale);
    }

    void createRenderComponent(const asset::CMeshHandle& mesh)
    {
      m_components.createRenderComponent(m_id, mesh);
    }

    void createPerspectiveCameraComponent(const sys::SPerspectiveCameraInfo& info, bool isMainCamera = false)
    {
      m_components.createPerspectiveCameraComponent(m_id, info, isMainCamera);
    }

    void createOrthographicCameraComponent(const sys::SOrthographicCameraInfo& info, bool isMainCamera = false)
    {
      m_components.createOrthographicCameraComponent(m_id, info, isMainCamera);
    }

    bool haveComponent(EComponentType type) const
    {
      return m_components.haveComponent(type);
    }

  private:
    EntityId m_id;
    CComponentContainer m_components;
  };
}