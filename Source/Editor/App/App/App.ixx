module;
export module Editor.App;
import :FpsCounter;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine.GraphicsEngine;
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

    CFpsCounter m_fpsCounter{};
    std::unique_ptr<wnd::CWindow> m_window                 = nullptr;
    std::unique_ptr<gfx::CGraphicsEngine> m_graphicsEngine = nullptr;
  };
}