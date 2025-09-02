module Editor.App;
import Engine.Platform.Window.WindowApp;
import <optional>;
import <memory>;


app::CApp::CApp()
{
  m_pWindow = std::make_unique<wnd::CWindow>(1200, 800);
}

app::CApp::~CApp() = default;

std::optional<int> app::CApp::go()
{
  while (true)
    if (const auto ecode = wnd::CWindow::processMessages())
      return *ecode;
  return std::nullopt;
}