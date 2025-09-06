module;
#include <Windows.h>
#include <comdef.h>
#include <optional>
#include <sstream>
#include <tchar.h>


export module Engine.Platform.Window.WindowApp;
export import Engine.Platform.Window.Keyboard;
export import Engine.Platform.Window.Mouse;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.EventSystem;

namespace wnd
{
  export class CWindow
  {
  public:
    CWindow(int32 width, int32 height);
    ~CWindow();
    CWindow(const CWindow&)            = delete;
    CWindow& operator=(const CWindow&) = delete;

    const WString& getTitle() const noexcept;
    void setTitle(const WString& str);
    static std::optional<int32> processMessages();

    HWND getHwnd() const noexcept;
    int32 windowWidth() const noexcept;
    int32 windowHeight() const noexcept;

    HINSTANCE getWindowInstance() const noexcept;
    const wchar_t* getWindowName() const noexcept;

    const CKeyboard& keyboard() const noexcept;
    const CMouse& mouse() const noexcept;

  private:
    static ATOM ensureWindowClass(HINSTANCE hInstance, const wchar_t* className) noexcept;
    static void releaseWindowClass(HINSTANCE hInstance, const wchar_t* className) noexcept;

    static LRESULT CALLBACK handleMsgSetup(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    static LRESULT CALLBACK handleMsgThunk(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    LRESULT handleMsg(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;

    CKeyboard m_keyboard{};
    CMouse m_mouse{};
    int32 m_windowWidth                = 0;
    int32 m_windowHeight               = 0;
    WString m_titleName                = L"DxEngine";
    const WString m_classId            = L"DxEngine";
    HWND m_wndHandle                   = nullptr;
    HINSTANCE m_hInstance              = nullptr;
    inline static long s_classRefCount = 0;
  };
}