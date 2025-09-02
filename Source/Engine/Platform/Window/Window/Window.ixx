module;
#include <Windows.h>
#include <comdef.h>
#include <optional>
#include <string>

export module Engine.Platform.Window.WindowApp;
export import Engine.Platform.Window.Keyboard;
export import Engine.Platform.Window.Mouse;


namespace wnd
{
  export class CWindow
  {
  public:
    CWindow(int width, int height);
    ~CWindow();
    CWindow(const CWindow&)            = delete;
    CWindow& operator=(const CWindow&) = delete;

    std::string getTitle();
    void setTitle(std::string str);
    static std::optional<int> processMessages();
    HWND getHwnd() const;

    int windowWidth() const;
    int windowHeight() const;

    HINSTANCE getWindowInstance();
    const CHAR* getWindowName();

    const CKeyboard& keyboard() const;
    const CMouse& mouse() const;

  private:
    void windowRegistry();
    static LRESULT CALLBACK handleMsgSetup(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    static LRESULT CALLBACK handleMsgThunk(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    LRESULT handleMsg(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;

    CKeyboard m_keyboard{};
    CMouse m_mouse{};
    int m_windowWidth                = 0;
    int m_windowHeight               = 0;
    std::string m_titleName          = "DxEngine";
    const std::string m_wndClassName = "DxEngine";
    HWND m_wndHandle;
    HINSTANCE m_hInstance;
  }; // class Window
} // namespace wnd