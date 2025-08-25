module;
#include <memory>
#include <optional>

export module App;
import WindowApp;

export namespace app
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