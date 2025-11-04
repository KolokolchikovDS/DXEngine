export module Engine.Runtime.Systems.Transform;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.EntityExport;
import <ranges>;
import <optional>;

namespace sys
{
  export class CTransformSystem
  {
    struct alignas(64) SDynamicObjectData
    {
      bool isMoving        = false;
      bool isRotating      = false;
      Rot rotation;
      Rot angularVelocity;
      Vec3 position;
      Vec3 velocity;
      Vec3 scale = Vec3::one();
    };

  public:
    void attachDynamicObject(EntityId, const Vec3& pos = Vec3::zero(), const Rot& rot = Rot::zero(), const Vec3& scale = Vec3::one());
    void detachDynamicObject(EntityId);

    
    void addVelocity(EntityId, const Vec3&);
    void addAngularVelocity(EntityId, const Rot&);
    
    void stopMoving(EntityId);
    void stopRotating(EntityId);
    
    void update(float dt) noexcept;

    Vec3 position(EntityId) const;
    Rot rotation(EntityId) const;
    Quat rotationQuat(EntityId ) const;
    Vec3 scale(EntityId) const;
    Matrix worldMatrix(EntityId) const noexcept;
    
  private:
    FHashFlatMap<EntityId, SDynamicObjectData> m_dynamicObjectsData;
    FHashFlatMap<EntityId, Matrix> m_staticObjectsTransform;
  };
}