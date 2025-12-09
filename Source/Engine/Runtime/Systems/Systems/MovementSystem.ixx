export module Engine.Runtime.Systems.Movement;

import Engine.Graphics.InstanceDataManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.ObjectId;
import Engine.Foundation.InstanceId;
import Engine.Foundation.RenderTypes;

import <ranges>;
import <optional>;

namespace sys
{
  export class CMovementSystem
  {
    struct SDynamicObjectMovementData // TODO: separate data
    {
      bool isMoving   = false;
      bool isRotating = false;
      Rot rotation;
      Rot angularVelocity;
      Vec3 position;
      Vec3 velocity;
      Vec3 scale = Vec3::one();
      core::CInstanceId instanceId{};
    };

  public:
    explicit CMovementSystem(gfx::CInstanceDataManager& instanceDataManager) : m_instanceDataManager{instanceDataManager} {}

    CMovementSystem(const CMovementSystem&)            = delete;
    CMovementSystem& operator=(const CMovementSystem&) = delete;

    void attachDynamicObject(
        core::CObjectId,
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one());
    void detachDynamicObject(core::CObjectId);

    void attachStaticObject(core::CObjectId, const Vec3& pos = Vec3::zero(), const Rot& rot = Rot::zero(), const Vec3& scale = Vec3::one());
    void detachStaticObject(core::CObjectId);

    void addVelocity(core::CObjectId, const Vec3&);
    void addAngularVelocity(core::CObjectId, const Rot&);

    void stopMoving(core::CObjectId);
    void stopRotating(core::CObjectId);

    void update(float dt) noexcept;

    Vec3 position(core::CObjectId) const;
    Rot rotation(core::CObjectId) const;
    Quat rotationQuat(core::CObjectId) const;
    Vec3 scale(core::CObjectId) const;
    Matrix worldMatrix(core::CObjectId) const noexcept;

    FVector<core::SCpuInstanceData> cpuInstanceData() const;
    FVector<core::SGpuInstanceData> gpuInstanceData() const;

    core::CInstanceId instanceId(core::CObjectId id) const;

  private:
    FHashFlatMap<core::CObjectId, SDynamicObjectMovementData> m_dynamicObjects;
    FHashFlatMap<core::CObjectId, core::SCpuInstanceData> m_staticObjects;

    gfx::CInstanceDataManager& m_instanceDataManager;
  };
}