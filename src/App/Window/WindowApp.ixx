module;
#include <Windows.h>
#include <comdef.h>
#include <optional>
#include <sstream>
#include <string>
#include <tchar.h>


export module WindowApp;
export import "App/Window/Keyboard.hpp";
export import "App/Window/Mouse.hpp";

namespace wnd
{
  class Keyboard;
  class Mouse;
}

namespace wnd
{
  export class Window
  {
  public:
    Window(int width, int height);
    ~Window();
    Window(const Window&)            = delete;
    Window& operator=(const Window&) = delete;

    std::string getTitle();
    void setTitle(std::string str);
    static std::optional<int> processMessages();
    HWND getHwnd() const;

    int windowWidth() const;
    int windowHeight() const;

    HINSTANCE getWindowInstance();
    const CHAR* getWindowName();

    const Keyboard* keyboard() const;
    const Mouse* mouse() const;

  private:
    void windowRegistry();
    static LRESULT CALLBACK handleMsgSetup(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    static LRESULT CALLBACK handleMsgThunk(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    LRESULT handleMsg(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;

    std::unique_ptr<Keyboard> m_pKeyboard = nullptr;
    std::unique_ptr<Mouse> m_pMouse       = nullptr;
    int m_windowWidth                     = 0;
    int m_windowHeight                    = 0;
    std::string m_titleName               = "DxEngine";
    const std::string m_wndClassName      = "DxEngine";
    HWND m_wndHandle;
    HINSTANCE m_hInstance;

  }; // class Window

} // namespace wnd
