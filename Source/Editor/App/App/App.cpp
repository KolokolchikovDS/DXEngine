module Editor.App;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine.GraphicsEngine;
import <optional>;
import <memory>;
import <cassert>;
import <string>;
import <format>;


app::CApp::CApp()
{
  wnd::SWindowParams windowParams{};

  m_window = std::make_unique<wnd::CWindow>(windowParams);
  assert(m_pWindow);

  m_graphicsEngine = std::make_unique<gfx::CGraphicsEngine>(m_window->getHwnd(), m_window->windowWidth(), m_window->windowHeight(), m_window->isFullScreen());
}

app::CApp::~CApp() = default;

std::optional<int32> app::CApp::go()
{
  while (true)
  {
    if (const auto oEcode = wnd::CWindow::processMessages(); oEcode.has_value())
      return oEcode.value();

    m_graphicsEngine->drawFrame();
    updateFps();
    
  }
  return std::nullopt;
}

void app::CApp::updateFps()
{
  if (const auto oFps = m_fpsCounter.calculateFps(); oFps.has_value())
  {
    const auto fps           = oFps.value();
    const auto mspf          = (fps > 0) ? (1000.0 / fps) : 0.0;
    const std::wstring title = std::format(L"FPS: {}  MSPF: {:.3f}", fps, mspf);
    m_window->setTitle(title.c_str());
  }
}