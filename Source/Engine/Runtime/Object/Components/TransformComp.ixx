export module Engine.Runtime.GameObject.TransformComp;
import Engine.Runtime.GameObject.BaseComp;
import Engine.Foundation.EntityExport;
import Engine.Runtime.Systems.Transform;
import Engine.Foundation.Math;

namespace object
{
  export class CTransformComp : public CBaseComp
  {
  public:
    explicit CTransformComp(
        sys::CTransformSystem& transSys,
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one());

    CTransformComp(const CTransformComp&)            = delete;
    CTransformComp& operator=(const CTransformComp&) = delete;

    CTransformComp(const CTransformComp&& rhs) noexcept
      : m_transformSystem{rhs.m_transformSystem}
    {
      setOwner(rhs.m_ownerId);
    }

    CTransformComp& operator=(CTransformComp&& rhs) noexcept
    {
      m_transformSystem = rhs.m_transformSystem;
      m_ownerId         = rhs.m_ownerId;
      return *this;
    }

    ~CTransformComp();
    
    Vec3 position() const;
    Rot rotation() const;
    Quat rotationQuat() const;
    Vec3 scale() const;

    void addVelocity(const Vec3&);
    void addAngularVelocity(const Rot&);

  private:
    void attachToSystem(const Vec3& pos = Vec3::zero(), const Rot& rot = Rot::zero(), const Vec3& scale = Vec3::one());
    void detachFromSystem();
    
    sys::CTransformSystem* m_transformSystem;
  };
}