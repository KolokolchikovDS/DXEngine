#include "App.hpp"

#include "App/WindowApp/WindowApp.hpp"

app::App::App()
{
  m_pWindow = std::make_unique<wnd::Window>(1200, 800);
}

app::App::~App() = default;

std::optional<int> app::App::go()
{
  while (true)
  {
    if (const auto ecode = wnd::Window::processMessages())
    {
      return *ecode;
    }
  }
  return std::nullopt;
}
