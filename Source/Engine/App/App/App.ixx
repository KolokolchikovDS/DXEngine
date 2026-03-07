export module Engine.App;
import :FpsCounter;

import Engine.Platform.Window.WindowApp;

import Engine.Foundation.CoreTypes;

import Engine.Graphics.Engine;
import Engine.Graphics.Core.Types;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Runtime.Input.System;
import Engine.Runtime.Debug.InfoBuilder;

import <optional>;


namespace app
{
  export class CApp
  {
  public:
    CApp();
    ~CApp();

    std::optional<int32> go();

  private:
    void gameLoop();
    void updateFps();
    void createTestScene();
    void defaultInputRegistration();

    CFpsCounter m_fpsCounter{};
    wnd::CWindow m_window;
    input::CInputSystem m_input;
    gfx::CGraphicsEngine m_graphics;
    asset::CAssetManager m_assetManager;

    ecs::CEcsScene m_ecsScene;
    debug::CDebugInfoBuilder m_debugInfo;
    
    FVector<gfx::SDebugLineRenderItem> m_linesQueue; // TODO: remove this test code
  };
}