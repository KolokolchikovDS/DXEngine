export module Engine.App;
import :FpsCounter;

import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.GraphicsEngine;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Gameplay.Scene;
import Engine.Runtime.Input.Controller;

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

    CFpsCounter m_fpsCounter{};
    FUniquePtr<wnd::CWindow> m_window                     = nullptr;
    FUniquePtr<input::CInputController> m_inputController = nullptr;
    FUniquePtr<gfx::CGraphicsEngine> m_graphics           = nullptr;
    FUniquePtr<asset::CAssetManager> m_assetManager       = nullptr;
    FUniquePtr<gameplay::CScene> m_scene                     = nullptr;
  };
}