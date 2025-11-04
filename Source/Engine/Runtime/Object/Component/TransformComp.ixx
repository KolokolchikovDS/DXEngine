export module Engine.Runtime.GameObject.TransformComp;
import Engine.Foundation.EntityExport;
import Engine.Runtime.Systems.Transform;
import Engine.Foundation.Math;

namespace object
{
  class CTransformComp
  {
  public:
    explicit CTransformComp(
        EntityId ownerId,
        sys::CTransformSystem& transSys,
        Vec3 pos   = Vec3::zero(),
        Rot rot    = Rot::zero(),
        Vec3 scale = Vec3::one());

    ~CTransformComp();

    Vec3 position() const;
    Rot rotation() const;
    Quat rotationQuat() const;
    Vec3 scale() const;

    void addVelocity(Vec3);
    void addAngularVelocity(Rot);

  private:
    void attachToSystem(Vec3 pos = Vec3::zero(), Rot rot = Rot::zero(), Vec3 scale = Vec3::one());
    void detachFromSystem();


    EntityId m_ownerId = -1;
    sys::CTransformSystem& m_transformSystem;
  };
}