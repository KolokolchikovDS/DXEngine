module;
#include <Shared/SharedRenderTypes.h>
#include <optional>
#include <string_view>
module Engine.App.SceneFactory;

import Engine.Foundation.AtmosphereModel;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Logger;

import Engine.Runtime.Gameplay.Ecs.Scene;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Assets.Manager;

namespace
{
  constexpr const char* c_demoSceneName = "bistro";

  FVector<core::EntityId> createLoadedScene(ecs::CScene& scene, const core::LoadedScene& loadedScene, FStringView name)
  {
    auto createdIds = scene.instantiateScene(loadedScene);
    logInfo("Instantiated ", createdIds.size(), " entities from scene ", name);
    return createdIds;
  }
}

SunData app::sunLight(float timeOfDayHours)
{
  const auto position = atmosphere::sunPosition(timeOfDayHours);
  return atmosphere::sunLight(position, SUN_INTENSITY);
}

app::SceneSetup app::createSceneSetup(ecs::CScene& scene)
{
  createMainCamera(scene);

  SceneSetup setup;
  setup.sun = app::sunLight(SUN_TIME_OF_DAY_HOURS);
  return setup;
}

void app::beginSceneLoad(asset::CAssetManager& assets, FStringView name)
{
  assets.beginLoadScene(name);
}

FStringView app::demoSceneName()
{
  return c_demoSceneName;
}

std::optional<FVector<core::EntityId>> app::pollSceneLoad(
    ecs::CScene& scene,
    asset::CAssetManager& assets,
    FStringView name)
{
  const auto* pLoadedScene = assets.pollLoadScene();
  if (!pLoadedScene)
    return std::nullopt;

  return createLoadedScene(scene, *pLoadedScene, name);
}

void app::createMainCamera(ecs::CScene& scene)
{
  const auto cameraId = scene.createCamera(
      Vec3{CAMERA_START_POS_X, CAMERA_START_POS_Y, CAMERA_START_POS_Z},
      Quat{Rot{0.0f, CAMERA_START_YAW_DEGREES, 0.0f}},
      ecs::PerspectiveCameraComp{.zNear = CAMERA_Z_NEAR, .zFar = CAMERA_Z_FAR, .verticalFov = CAMERA_FOV_DEGREES});
  scene.setMainCamera(cameraId);
}