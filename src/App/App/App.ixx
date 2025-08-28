export module App;
import WindowApp;
import <optional>;
import <memory>;

namespace app
{
  export class CApp
  {
  public:
    CApp();
    ~CApp();

    std::optional<int> go();

  private:
    std::unique_ptr<wnd::CWindow> m_pWindow = nullptr;
  };
}