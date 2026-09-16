module;
#include <Shared/SharedRenderTypes.h>
#include <optional>
export module Engine.App.SceneFactory;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;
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

  // Camera and sun only: the scene itself is loaded asynchronously after the menu selection.
  export SceneSetup createSceneSetup(ecs::CScene& scene);

  // Light of the sun at the given hour of the analytic day: direction from the sun path, colour
  // and strength from the atmosphere.
  export SunData sunLight(float timeOfDayHours);

  // Starts the asynchronous load of the named scene.
  export void beginSceneLoad(asset::CAssetManager& assets, FStringView name);

  // Instantiates the scene as soon as its asynchronous load finished. Returns the created entity ids
  // exactly once, on the frame the scene becomes available; nullopt while the load is in flight.
  export std::optional<FVector<core::EntityId>> pollSceneLoad(
      ecs::CScene& scene,
      asset::CAssetManager& assets,
      FStringView name);
}
