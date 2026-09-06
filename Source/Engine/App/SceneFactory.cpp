module;
#include <Shared/SharedRenderTypes.h>
#include <string_view>
module Engine.App.SceneFactory;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Logger;

import Engine.Runtime.Gameplay.Ecs.Scene;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Assets.Manager;

namespace
{
  void createLoadedScene(asset::CAssetManager& assets, ecs::CScene& scene, FStringView sceneName)
  {
    const auto* pLoadedScene = assets.loadScene(sceneName);
    if (!pLoadedScene)
    {
      logWarning("Scene not found: ", sceneName);
      return;
    }

    const auto createdIds = scene.instantiateScene(*pLoadedScene);
    logInfo("Instantiated ", createdIds.size(), " entities from scene ", sceneName);
  }
}

app::SceneSetup app::createDemoScene(ecs::CScene& scene, asset::CAssetManager& assets)
{
  createMainCamera(scene);

  SceneSetup setup;
  const auto sunDirection         = Vec3{SUN_DIRECTION_X, SUN_DIRECTION_Y, SUN_DIRECTION_Z}.normalize();
  setup.sun.directionAndIntensity = Vec4{sunDirection.x(), sunDirection.y(), sunDirection.z(), SUN_INTENSITY};
  setup.sun.colorAndPadding       = Vec4{SUN_COLOR_R, SUN_COLOR_G, SUN_COLOR_B, 0.0f};

  createLoadedScene(assets, scene, "bistro");
  return setup;
}

void app::createMainCamera(ecs::CScene& scene)
{
  const auto cameraId = scene.createCamera(
      Vec3{CAMERA_START_POS_X, CAMERA_START_POS_Y, CAMERA_START_POS_Z},
      Quat{Rot{0.0f, CAMERA_START_YAW_DEGREES, 0.0f}},
      ecs::PerspectiveCameraComp{.zNear = CAMERA_Z_NEAR, .zFar = CAMERA_Z_FAR, .verticalFov = CAMERA_FOV_DEGREES});
  scene.setMainCamera(cameraId);
}