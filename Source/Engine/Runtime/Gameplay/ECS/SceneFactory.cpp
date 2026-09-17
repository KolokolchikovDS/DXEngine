module;
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
#include <utility>
module Engine.Runtime.Gameplay.Ecs.SceneFactory;

import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import Engine.Foundation.RenderTypes;
import Engine.Runtime.Assets.MeshAsset;

namespace
{
  constexpr float c_fixtureLightRange = 20.0f;
}

ecs::CSceneFactory::CSceneFactory(EcsWorldType& world)
  : m_world{world}
{
}

core::EntityId ecs::CSceneFactory::createMeshObject(
    const asset::CMeshAsset& mesh,
    const Vec3& position,
    const Quat& rotation,
    const Vec3& scale)
{
  core::EntityId firstId = 0;
  for (const auto& part : mesh.parts())
  {
    const auto id = addBaseEntity(
        position,
        rotation,
        scale,
        part.gpuMeshId,
        static_cast<int32>(part.materialId),
        part.bounds);
    if (firstId == 0)
      firstId = id;
  }
  return firstId;
}

core::EntityId ecs::CSceneFactory::createCamera(const Vec3& position, const Quat& rotation, const PerspectiveCameraComp& camera)
{
  return addCameraEntity(position, rotation, camera);
}

core::EntityId ecs::CSceneFactory::addBaseEntity(
    const Vec3& position,
    const Quat& rotation,
    const Vec3& scale,
    core::CGpuMeshId meshId,
    int32 materialId,
    const Vec4& sphere)
{
  return m_world.add<BaseArchetype>(
      PositionComp{.position = position},
      RotationComp{.rotation = rotation},
      VelocityComp{},
      AngularVelocityComp{},
      RenderComp{.sphere = sphere, .meshId = meshId, .materialId = materialId, .scale = scale});
}

core::EntityId ecs::CSceneFactory::addCameraEntity(const Vec3& position, const Quat& rotation, PerspectiveCameraComp camera)
{
  return m_world.add<CameraArchetype>(
      PositionComp{.position = position},
      RotationComp{.rotation = rotation},
      VelocityComp{},
      AngularVelocityComp{},
      std::move(camera));
}

core::EntityId ecs::CSceneFactory::addLightEntity(const Vec3& position, const Quat& rotation, LightComp light)
{
  return m_world.add<LightArchetype>(
      PositionComp{.position = position},
      RotationComp{.rotation = rotation},
      std::move(light));
}

FVector<core::EntityId> ecs::CSceneFactory::instantiateScene(const core::LoadedScene& scene)
{
  FVector<core::EntityId> createdIds;

  for (const auto& node : scene.nodes)
  {
    const auto decomposition = math::decomposeWorldMatrix(node.worldTransform);

    if (node.meshIndex >= 0 && node.meshIndex < static_cast<int32>(scene.meshRanges.size()))
    {
      const auto& range = scene.meshRanges[static_cast<size_t>(node.meshIndex)];
      for (uint32 partIdx = range.firstMesh; partIdx < range.firstMesh + range.meshCount; ++partIdx)
      {
        if (partIdx >= static_cast<uint32>(scene.meshes.size()))
          break;

        const auto id = addBaseEntity(
            decomposition.position,
            decomposition.rotation,
            decomposition.scale,
            scene.meshes[partIdx],
            {},
            scene.meshBounds[partIdx]);
        createdIds.push_back(id);

        if (partIdx < static_cast<uint32>(scene.lightFixtures.size()))
        {
          const auto& fixture = scene.lightFixtures[partIdx];
          if (fixture.w() > 0.0f)
          {
            // The placement lives in the node transform while the vertices stay in local space, so the
            // emissive geometry can sit far away from the node origin: the fixture light follows the
            // part's bounds instead of the node position.
            const auto& bounds       = scene.meshBounds[partIdx];
            const auto lightPosition = math::transformPoint(node.worldTransform, Vec3{bounds.x(), bounds.y(), bounds.z()});

            LightComp light{};
            light.type           = LIGHT_TYPE_POINT;
            light.color          = Vec3{fixture.x(), fixture.y(), fixture.z()};
            light.intensity      = fixture.w();
            light.range          = c_fixtureLightRange;
            light.innerConeAngle = 0.0f;
            light.outerConeAngle = 0.0f;
            createdIds.push_back(addLightEntity(lightPosition, decomposition.rotation, light));
          }
        }
      }
    }

    if (node.cameraIndex >= 0 && node.cameraIndex < static_cast<int32>(scene.cameras.size()))
    {
      const auto& camera = scene.cameras[static_cast<size_t>(node.cameraIndex)];
      PerspectiveCameraComp cameraComp{};
      cameraComp.zNear          = camera.znear;
      cameraComp.zFar           = camera.zfar;
      cameraComp.verticalFov    = camera.yfov * 180.0f / 3.14159265358979323846f;
      cameraComp.viewportAspect = camera.aspect > 0.0f ? camera.aspect : 0.75f;
      createdIds.push_back(addCameraEntity(decomposition.position, decomposition.rotation, cameraComp));
    }

    if (node.lightIndex >= 0 && node.lightIndex < static_cast<int32>(scene.lights.size()))
    {
      const auto& light = scene.lights[static_cast<size_t>(node.lightIndex)];
      LightComp lightComp{};
      lightComp.type           = static_cast<int32>(light.type);
      lightComp.color          = light.color;
      lightComp.intensity      = light.intensity;
      lightComp.range          = light.range;
      lightComp.innerConeAngle = light.innerConeAngle;
      lightComp.outerConeAngle = light.outerConeAngle;
      createdIds.push_back(addLightEntity(decomposition.position, decomposition.rotation, lightComp));
    }
  }

  return createdIds;
}