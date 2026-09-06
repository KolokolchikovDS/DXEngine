module;
#include <Shared/SharedRenderTypes.h>
#include <optional>
export module Engine.App;
import Engine.App.Timer;

import Engine.Platform.Window.WindowApp;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Math;

import Engine.Graphics.Renderer;
import Engine.Graphics.Core.Types;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Runtime.Input.System;
import Engine.Runtime.Debug.InfoBuilder;
import Engine.Runtime.Debug.DrawManager;


namespace app
{
  export class CApplication
  {
  public:
    CApplication();

    std::optional<int32> go();

  private:
    void gameLoop();
    void createTestScene();
    void defaultInputRegistration();
    void onAppPaused() { m_appPaused = true; }
    void onAppResumed() { m_appPaused = false; }
    core::DebugInfoData debugInfoData() const;
    void buildTextTest();
    void updateRenderMode();

    uint32 m_renderMode = RENDER_MODE_LIT;
    uint32 m_cullingFlags = CULL_FLAG_CPU | CULL_FLAG_GPU_INSTANCE | CULL_FLAG_GPU_MESHLET | CULL_FLAG_GPU_OCCLUSION_HZB;
    bool m_showDebugInfo = false;
    bool m_debugTogglePrev = false;
    bool m_cullingTogglePrev = false;
    bool m_occlusionTogglePrev = false;
    bool m_cullingPreviewActive = false;
    bool m_cullingPreviewTogglePrev = false;
    bool m_showTextTest = false;
    bool m_textTestTogglePrev = false;
    bool m_textTestReady = false;
    FVector<core::CharacterRenderPayload> m_textTestGlyphs;
    Vec4 m_textTestRect{};
    bool m_appPaused = false;
    SunData m_sun{};

    EventHandler<> m_pauseHandler;
    EventHandler<> m_resumeHandler;

    CAppTimer m_timer;
    wnd::CWindow m_window;
    input::CInputSystem m_input;
    gfx::CRenderer m_renderer;
    asset::CAssetManager m_assetManager;

    ecs::CScene m_ecsScene;
    debug::CDebugInfoBuilder m_debugInfo;
    debug::CDebugDrawManager m_debugDraw;
  };
}