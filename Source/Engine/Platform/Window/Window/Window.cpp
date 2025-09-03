module;
#include <Windows.h>
#include <cassert>
#include <comdef.h>
#include <optional>
#include <sstream>

#include <tchar.h>

module Engine.Platform.Window.WindowApp;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;

wnd::CWindow::CWindow(int32 width, int32 height)
  : m_windowWidth(width),
    m_windowHeight(height)
{
  windowRegistry();

  int32 screenWidth  = ::GetSystemMetrics(SM_CXSCREEN);
  int32 screenHeight = ::GetSystemMetrics(SM_CYSCREEN);

  RECT windowRect = {0, 0, static_cast<LONG>(m_windowWidth), static_cast<LONG>(m_windowHeight)};
  ::AdjustWindowRect(&windowRect, WS_OVERLAPPEDWINDOW, FALSE);

  int32 windowWidth  = windowRect.right - windowRect.left;
  int32 windowHeight = windowRect.bottom - windowRect.top;

  int32 windowX = std::max<int32>(0, (screenWidth - windowWidth) / 2);
  int32 windowY = std::max<int32>(0, (screenHeight - windowHeight) / 2);

  m_wndHandle = CreateWindowExA(
      0,
      m_wndClassName.c_str(),
      getTitle().c_str(),
      WS_OVERLAPPEDWINDOW,
      windowX,
      windowY,
      windowWidth,
      windowHeight,
      nullptr,
      nullptr,
      m_hInstance,
      this);

  assert(m_wndHandle && "Failed to create window");
  logInfo("Window was created");

  UpdateWindow(m_wndHandle);
  ShowWindow(m_wndHandle, SW_SHOW);
}

wnd::CWindow::~CWindow()
{
  if (m_wndHandle)
  {
    DestroyWindow(m_wndHandle);
    m_wndHandle = nullptr;
  }
  UnregisterClass(m_wndClassName.c_str(), m_hInstance);
}

String wnd::CWindow::getTitle()
{
  return m_titleName;
}

void wnd::CWindow::setTitle(String str)
{
  if (SetWindowText(m_wndHandle, str.c_str()) == 0)
    assert(m_wndHandle && "SET TITLE ERROR");
  m_titleName = str;
}

std::optional<int32> wnd::CWindow::processMessages()
{
  MSG msg;
  while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
  {
    if (msg.message == WM_QUIT)
      return static_cast<int32>(msg.wParam);

    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  return std::nullopt;
}

HWND wnd::CWindow::getHwnd() const
{
  return m_wndHandle;
}

int32 wnd::CWindow::windowWidth() const
{
  return m_windowWidth;
}

int32 wnd::CWindow::windowHeight() const
{
  return m_windowHeight;
}

HINSTANCE wnd::CWindow::getWindowInstance()
{
  return m_hInstance;
}

const CHAR* wnd::CWindow::getWindowName()
{
  return m_wndClassName.c_str();
}

const wnd::CKeyboard& wnd::CWindow::keyboard() const
{
  return m_keyboard;
}

const wnd::CMouse& wnd::CWindow::mouse() const
{
  return m_mouse;
}

void wnd::CWindow::windowRegistry()
{
  WNDCLASSEX wcex = {};

  wcex.cbSize        = sizeof(WNDCLASSEX);
  wcex.style         = CS_HREDRAW | CS_VREDRAW;
  wcex.lpfnWndProc   = handleMsgSetup;
  wcex.cbClsExtra    = 0;
  wcex.cbWndExtra    = 0;
  wcex.hInstance     = m_hInstance;
  wcex.hCursor       = ::LoadCursor(NULL, IDC_ARROW);
  wcex.hbrBackground = nullptr;
  wcex.lpszMenuName  = nullptr;
  wcex.lpszClassName = m_wndClassName.c_str();

  RegisterClassEx(&wcex);

  logInfo("Window was registered");
}

LRESULT wnd::CWindow::handleMsgSetup(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
  if (msg == WM_NCCREATE)
  {
    const CREATESTRUCTW* const pCreate = reinterpret_cast<CREATESTRUCTW*>(lParam);
    CWindow* const pWnd                = static_cast<CWindow*>(pCreate->lpCreateParams);
    SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pWnd));
    SetWindowLongPtr(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&CWindow::handleMsgThunk));
    return pWnd->handleMsg(hWnd, msg, wParam, lParam);
  }
  return DefWindowProc(hWnd, msg, wParam, lParam);
}

LRESULT wnd::CWindow::handleMsgThunk(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
  CWindow* const pWnd = reinterpret_cast<CWindow*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
  return pWnd->handleMsg(hWnd, msg, wParam, lParam);
}

LRESULT wnd::CWindow::handleMsg(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
  switch (msg)
  {
  case WM_CLOSE:
    PostQuitMessage(0);
    return 0;

  case WM_KILLFOCUS:
    m_keyboard.clearState();
    break;

  case WM_KEYDOWN:
  case WM_SYSKEYDOWN:
  {
    if (!(lParam & 0x40000000) || m_keyboard.isAutoRepeatEnabled())
      m_keyboard.onKeyPressed(static_cast<unsigned char>(wParam));
    break;
  }

  case WM_KEYUP:
  case WM_SYSKEYUP:
    m_keyboard.onKeyReleased(static_cast<unsigned char>(wParam));
    break;

  case WM_CHAR:
    m_keyboard.onChar(static_cast<unsigned char>(wParam));
    break;

  case WM_MOUSEMOVE:
  {
    POINTS pt = MAKEPOINTS(lParam);
    if (pt.x >= 0 && pt.x <= m_windowWidth && pt.y >= 0 && pt.y <= m_windowHeight)
    {
      m_mouse.onMouseMove(pt.x, pt.y);

      if (!m_mouse.isInWindow())
      {
        SetCapture(hWnd);
        m_mouse.onMouseEnter();
      }
    }
    else
    {
      if (m_mouse.isLeftPressed() || m_mouse.isRightPressed())
        m_mouse.onMouseMove(pt.x, pt.y);
      else
      {
        ReleaseCapture();
        m_mouse.onMouseLeave();
      }
    }
    break;
  }

  case WM_LBUTTONDOWN:
    m_mouse.onLeftIsPressed();
    break;

  case WM_LBUTTONUP:
    m_mouse.onLeftIsReleased();
    break;

  case WM_RBUTTONDOWN:
    m_mouse.onRightIsPressed();
    break;

  case WM_RBUTTONUP:
    m_mouse.onRightIsReleased();
    break;

  case WM_MBUTTONDOWN:
    m_mouse.onWheelIsPressed();
    break;

  case WM_MBUTTONUP:
    m_mouse.onWheelIsReleased();
    break;

  case WM_MOUSEWHEEL:
  {
    int32 delta = GET_WHEEL_DELTA_WPARAM(wParam);
    m_mouse.onWheelDelta(delta);
    break;
  }

  //case WM_ACTIVATE:
  //{
  //  if (LOWORD(wParam) == WA_INACTIVE)
  //  {
  //    //pApp->OnStop();
  //  }
  //  else
  //  {
  //    // pApp->OnStart();
  //  }
  //  break;
  //}
  //case WM_ENTERSIZEMOVE:
  //{
  //  //pApp->OnStop();
  //  break;
  //}
  case WM_EXITSIZEMOVE:
  {
    RECT clientRect;
    GetClientRect(hWnd, &clientRect);
    UINT newWidth  = static_cast<int32>(clientRect.right - clientRect.left);
    UINT newHeight = static_cast<int32>(clientRect.bottom - clientRect.top);

    //if (newWidth == m_windowWidth && newHeight == m_windowHeight)
    //{
    //  //pApp->OnStart();
    //}
    //else
    //{
    //  m_windowWidth  = newWidth;
    //  m_windowHeight = newHeight;
    //  //pApp->OnResize(Width, Height);
    //  //pApp->OnStart();
    //}

    break;
  }
  }

  return DefWindowProc(hWnd, msg, wParam, lParam);
}