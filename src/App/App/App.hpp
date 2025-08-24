#include <memory>
#include <optional>

import WindowApp;

namespace app
{
  class App
  {
  public:
    App();
    ~App();

    std::optional<int> go();

  private:
    std::unique_ptr<wnd::Window> m_pWindow = nullptr;
  };
}