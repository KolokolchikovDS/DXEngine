module;
#include <Shared/SharedRenderTypes.h>
#include <string_view>
export module Engine.Runtime.Gameplay.Ecs.SceneFactory;

import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Gameplay.Ecs.Archetypes;

import Engine.Foundation.EntityId;
import Engine.Foundation.IdsExport;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;


namespace ecs
{
  export class CSceneFactory
  {
  public:
    explicit CSceneFactory(EcsWorldType& world);

    core::EntityId createMeshObject(
        const asset::CMeshAsset& mesh,
        const Vec3& position,
        const Quat& rotation,
        const Vec3& scale = Vec3{1.0f, 1.0f, 1.0f});

    core::EntityId createCamera(
        const Vec3& position,
        const Quat& rotation,
        const PerspectiveCameraComp& camera = {});

    FVector<core::EntityId> instantiateScene(const core::LoadedScene& scene);

  private:
    core::EntityId addBaseEntity(
        const Vec3& position,
        const Quat& rotation,
        const Vec3& scale,
        core::CGpuMeshId meshId,
        int32 materialId,
        const Vec4& sphere);
    core::EntityId addCameraEntity(const Vec3& position, const Quat& rotation, PerspectiveCameraComp camera);
    core::EntityId addLightEntity(const Vec3& position, const Quat& rotation, LightComp light);

    EcsWorldType& m_world;
  };
}