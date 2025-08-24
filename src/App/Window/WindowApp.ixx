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
  private:
    class WindowClass
    {
    public:
      static const CHAR* getName();
      static HINSTANCE getInstance();

    private:
      WindowClass();
      ~WindowClass();
      WindowClass(const WindowClass&)            = delete;
      WindowClass& operator=(const WindowClass&) = delete;

      static inline const std::string m_wndClassName = "DxEngine";
      static WindowClass m_wndClass;
      HINSTANCE m_hInstance;

    }; // class WindowClass

  public:
    Window(int width, int height);
    ~Window();
    Window(const Window&)               = delete;
    Window& operator=(const Window&) = delete;

    std::string getTitle();
    void setTitle(std::string str);
    static std::optional<int> processMessages();
    HWND getHwnd() const;

    int windowWidth() const;
    int windowHeight() const;

    static HINSTANCE getWindowInstance();
    static const CHAR* getWindowName();

    const Keyboard* keyboard() const;
    const Mouse* mouse() const;

  private:
    std::unique_ptr<Keyboard> m_pKeyboard = nullptr;
    std::unique_ptr<Mouse> m_pMouse       = nullptr;
    int m_windowWidth                     = 0;
    int m_windowHeight                    = 0;
    std::string m_titleName               = "DxEngine";
    HWND m_wndHandle;

    static LRESULT CALLBACK handleMsgSetup(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    static LRESULT CALLBACK handleMsgThunk(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    LRESULT handleMsg(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;

  }; // class Window

} // namespace wnd
