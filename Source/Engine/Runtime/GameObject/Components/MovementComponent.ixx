export module Engine.Runtime.GameObject.MovementComponent;
import Engine.Runtime.Systems.Movement;
import Engine.Foundation.Math;
import Engine.Foundation.ObjectId;

namespace object
{
  export class CMovementComponent
  {
  public:
    explicit CMovementComponent(
        core::CObjectId,
        sys::CMovementSystem*,
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one());

    CMovementComponent(const CMovementComponent&)            = delete;
    CMovementComponent& operator=(const CMovementComponent&) = delete;

    CMovementComponent(const CMovementComponent&& rhs) noexcept
      : m_ownerId{rhs.m_ownerId},
        m_movementSystem{rhs.m_movementSystem}
    {
    }

    CMovementComponent& operator=(CMovementComponent&& rhs) noexcept
    {
      m_movementSystem = rhs.m_movementSystem;
      m_ownerId        = rhs.m_ownerId;
      return *this;
    }

    ~CMovementComponent();

    Vec3 position() const;
    Rot rotation() const;
    Quat rotationQuat() const;
    Vec3 scale() const;

    void addVelocity(const Vec3&);
    void addAngularVelocity(const Rot&);

  private:
    core::CObjectId m_ownerId = core::CObjectId::invalid();
    sys::CMovementSystem* m_movementSystem;
  };
}