module;
#include <Shared/SharedRenderTypes.h>
export module Engine.App.SceneFactory;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

export namespace app
{
  export struct SceneSetup
  {
    SunData sun;
  };

  export FStringView demoSceneName();

  export void createMainCamera(ecs::CScene& scene);

  // Camera and sun only: the demo scene itself is loaded asynchronously.
  export SceneSetup createSceneSetup(ecs::CScene& scene);

  // Starts the asynchronous load of the demo scene.
  export void beginDemoSceneLoad(asset::CAssetManager& assets);

  // Instantiates the demo scene as soon as its asynchronous load finished. Returns true on the frame the
  // scene becomes available.
  export bool pollDemoScene(ecs::CScene& scene, asset::CAssetManager& assets);
}
