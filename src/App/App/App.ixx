export module App;
import WindowApp;

import <optional>;
import <memory>;

export namespace app
{
  class App
  {
  public:
    App();
    ~App();

    std::optional<int> go();

  private:
    std::unique_ptr<wnd::CWindow> m_pWindow = nullptr;
  };
}