module;
#include <Shared/SharedRenderTypes.h>
export module Engine.App.SceneFactory;

import Engine.Foundation.RenderTypes;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

export namespace app
{
  export struct SceneSetup
  {
    SunData sun;
  };

  export void createMainCamera(ecs::CScene& scene);

  export SceneSetup createDemoScene(ecs::CScene& scene, asset::CAssetManager& assets);
}