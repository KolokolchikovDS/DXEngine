module;
#include <magic_enum/magic_enum.hpp>

export module Editor.App;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import <optional>;
import <memory>;

namespace app
{
  export class CApp
  {
  public:
    CApp();
    ~CApp();

    std::optional<int32> go();

  private:
    std::unique_ptr<wnd::CWindow> m_pWindow = nullptr;
  };
}