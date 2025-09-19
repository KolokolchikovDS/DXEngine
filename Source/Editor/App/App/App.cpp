module Editor.App;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine;
import <optional>;
import <memory>;
import <cassert>;


app::CApp::CApp()
{
  wnd::SWindowParams windowParams{};

  m_pWindow = std::make_unique<wnd::CWindow>(windowParams);
  assert(m_pWindow);

  m_pRenderer = std::make_unique<gfx::CRenderer>(m_pWindow->getHwnd(), m_pWindow->windowWidth(), m_pWindow->windowHeight(), m_pWindow->isFullScrean());
}

app::CApp::~CApp() = default;

std::optional<int32> app::CApp::go()
{
  while (true)
  {
    if (const auto ecode = wnd::CWindow::processMessages())
      return *ecode;

    m_pRenderer->drawFrame();
  }


  return std::nullopt;
}