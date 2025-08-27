module App;
import WindowApp;

import <optional>;
import <memory>;

app::App::App()
{
  m_pWindow = std::make_unique<wnd::CWindow>(1200, 800);
}

app::App::~App() = default;

std::optional<int> app::App::go()
{
  while (true)
  {
    if (const auto ecode = wnd::CWindow::processMessages())
    {
      return *ecode;
    }
  }
  return std::nullopt;
}
