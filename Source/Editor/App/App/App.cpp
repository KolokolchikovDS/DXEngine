module Editor.App;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine.Renderer;
import <optional>;
import <memory>;
import <cassert>;
import <string>;
import <format>;


app::CApp::CApp()
{
  wnd::SWindowParams windowParams{};

  m_pWindow = std::make_unique<wnd::CWindow>(windowParams);
  assert(m_pWindow);

  m_pRenderer = std::make_unique<gfx::CRenderer>(m_pWindow->getHwnd(), m_pWindow->windowWidth(), m_pWindow->windowHeight(), m_pWindow->isFullScreen());
}

app::CApp::~CApp() = default;

std::optional<int32> app::CApp::go()
{
  while (true)
  {
    if (const auto oEcode = wnd::CWindow::processMessages(); oEcode.has_value())
      return oEcode.value();

    m_pRenderer->drawFrame();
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
    m_pWindow->setTitle(title.c_str());
  }
}