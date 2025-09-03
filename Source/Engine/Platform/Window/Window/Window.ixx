module;
#include <Windows.h>
#include <comdef.h>
#include <optional>

export module Engine.Platform.Window.WindowApp;
export import Engine.Platform.Window.Keyboard;
export import Engine.Platform.Window.Mouse;
import Engine.Foundation.CoreTypes;


namespace wnd
{
  export class CWindow
  {
  public:
    CWindow(int32 width, int32 height);
    ~CWindow();
    CWindow(const CWindow&)            = delete;
    CWindow& operator=(const CWindow&) = delete;

    String getTitle();
    void setTitle(String str);
    static std::optional<int32> processMessages();
    HWND getHwnd() const;

    int32 windowWidth() const;
    int32 windowHeight() const;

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
    int32 m_windowWidth                = 0;
    int32 m_windowHeight               = 0;
    String m_titleName          = "DxEngine";
    const String m_wndClassName = "DxEngine";
    HWND m_wndHandle;
    HINSTANCE m_hInstance;
  }; 
} 