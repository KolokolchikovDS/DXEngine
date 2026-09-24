module;
#include <Shared/SharedRenderTypes.h>
#include <optional>
#include <chrono>
export module Engine.App;
import Engine.App.Timer;
import Engine.App.DebugOverlay;
import Engine.App.LoadingScreen;
import Engine.App.SceneFactory;
import Engine.App.SceneMenu;
import Engine.App.ToggleButton;
import Engine.App.CullingSettings;
import Engine.App.RenderMode;
import Engine.App.UpscalerSettings;
import Engine.App.CloudShadowSettings;
import Engine.App.SsaoSettings;

import Engine.Platform.Window.WindowApp;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.Math;

import Engine.Graphics.Renderer;
import Engine.Graphics.Core.Types;
import Engine.Graphics.DLSS;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Runtime.Input.System;
import Engine.Runtime.Debug.DrawManager;


namespace app
{
  enum class EAppFlow : uint8
  {
    Menu,
    Loading,
    Running
  };

  export class CApplication
  {
  public:
    CApplication();

    std::optional<int32> go();

  private:
    void gameLoop();
    void defaultInputRegistration();
    void beginSceneSwitch(const FString& name);
    void frameCameraOnScene();
    void onAppPaused() { m_appPaused = true; }
    void onAppResumed() { m_appPaused = false; }

    bool m_appPaused = false;
    SunData m_sun{};
    float m_timeOfDayHours = 0.0f;
    // The frames the resampled direct light of the ray traced path gets to fill its history before the
    // shading may light the frame by it (see the path change in the frame).
    uint32 m_rtDiWarmupFrames = 0;

    EAppFlow m_flow = EAppFlow::Menu;
    FString m_activeScene;
    FVector<core::EntityId> m_sceneEntities;
    // The extents of the loaded scene's renderables, taken when the camera is framed on it and handed to
    // the renderer with every frame: the traced indirect light's volume is fitted to them.
    Vec4 m_sceneBoundsMin{};
    Vec4 m_sceneBoundsMax{};
    bool m_sceneBoundsValid = false;
    uint64 m_loadFrameCount = 0;
    float m_worstLoadSliceMs = 0.0f;
    std::chrono::steady_clock::time_point m_loadStartTime{};

    EventHandler<> m_pauseHandler;
    EventHandler<> m_resumeHandler;

    CAppTimer m_timer;
    wnd::CWindow m_window;
    input::CInputSystem m_input;
    gfx::CRenderer m_renderer;
    asset::CAssetManager m_assetManager;

    ecs::CScene m_ecsScene;
    debug::CDebugDrawManager m_debugDraw;

    CDebugOverlay m_debugOverlay;
    CLoadingScreen m_loadingScreen;
    CSceneMenu m_sceneMenu;
    CToggleButton m_escToggle;
    CCullingSettings m_cullingSettings;
    CRenderMode m_renderMode;
    CUpscalerSettings m_upscalerSettings;
    CSsaoSettings m_ssaoSettings;
    CCloudShadowSettings m_cloudShadowSettings;
  };
}