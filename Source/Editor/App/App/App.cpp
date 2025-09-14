module Editor.App;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine;
import <optional>;
import <memory>;


app::CApp::CApp()
{
  m_pWindow = std::make_unique<wnd::CWindow>(1200, 800);
  m_pRenderer = std::make_unique<gfx::CRenderer>();
}

app::CApp::~CApp() = default;

std::optional<int32> app::CApp::go()
{
  while (true)
    if (const auto ecode = wnd::CWindow::processMessages())
      return *ecode;
  return std::nullopt;
}