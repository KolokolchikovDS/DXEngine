module;
export module Editor.App;
import :FpsCounter;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine;
import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Scene;
import <optional>;
import <memory>;

namespace app
{
  export class CApp
  {
  public:
    CApp();
    ~CApp();

    std::optional<int32> go();

  private:
    void updateFps();
    void createTestScene();

    CFpsCounter m_fpsCounter{};
    FUniquePtr<wnd::CWindow> m_window                 = nullptr;
    FUniquePtr<gfx::CGraphicsEngine> m_graphicsEngine = nullptr;
    FUniquePtr<asset::CAssetManager> m_assetManager   = nullptr;
    FUniquePtr<scene::CScene> m_scene                 = nullptr;
  };
}