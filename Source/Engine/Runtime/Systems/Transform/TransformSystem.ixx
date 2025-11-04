export module Engine.Runtime.Systems.Transform;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.EntityExport;
import <ranges>;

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
    void addVelocity(EntityId id, const Vec3& vel)
    {
      if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
      {
        auto& dynamicObject = it->second;
        dynamicObject.velocity += vel;
        dynamicObject.isMoving = true;
      }
    }

    void addAngularVelocity(EntityId id, const Rot& angVel)
    {
      if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
      {
        auto& dynamicObject = it->second;
        dynamicObject.angularVelocity += angVel;
        dynamicObject.isRotating = true;
      }
    }

    void stopMoving(EntityId id)
    {
      if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
      {
        auto& dynamicObject = it->second;
        dynamicObject.velocity.resetToZero();
        dynamicObject.isMoving = false;
      }
    }

    void stopRotating(EntityId id)
    {
      if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
      {
        auto& dynamicObject = it->second;
        dynamicObject.angularVelocity.resetToZero();
        dynamicObject.isRotating = false;
      }
    }


    void update(float dt) noexcept
    {
      for (auto& data : m_dynamicObjectsData | std::views::values)
      {
        if (data.isMoving)
          data.position += data.velocity * dt;

        if (data.isRotating)
          data.rotation += data.angularVelocity * dt;
      }
    }

  private:
    FHashFlatMap<EntityId, SDynamicObjectData> m_dynamicObjectsData;
    FHashFlatMap<EntityId, Matrix> m_staticObjectsTransform;
  };
}