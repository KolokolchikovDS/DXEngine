module;
#include "App/Window/Keyboard.hpp"
#include "App/Window/Mouse.hpp"

#include <Windows.h>
#include <comdef.h>
#include <optional>
#include <sstream>
#include <string>
#include <tchar.h>
#include <cassert>

module WindowApp;

wnd::Window::WindowClass wnd::Window::WindowClass::m_wndClass;

const CHAR* wnd::Window::WindowClass::getName()
{
  return m_wndClassName.c_str();
}

HINSTANCE wnd::Window::WindowClass::getInstance()
{
  return m_wndClass.m_hInstance;
}

wnd::Window::WindowClass::WindowClass() : m_hInstance(GetModuleHandle(nullptr))
{
  WNDCLASSEX wcex = {};

  wcex.cbSize        = sizeof(WNDCLASSEX);
  wcex.style         = CS_HREDRAW | CS_VREDRAW;
  wcex.lpfnWndProc   = handleMsgSetup;
  wcex.cbClsExtra    = 0;
  wcex.cbWndExtra    = 0;
  wcex.hInstance     = getInstance();
  wcex.hIcon         = ::LoadIcon(m_hInstance, NULL);
  wcex.hCursor       = ::LoadCursor(NULL, IDC_ARROW);
  wcex.hbrBackground = nullptr;
  wcex.lpszMenuName  = nullptr;
  wcex.lpszClassName = getName();
  wcex.hIconSm       = ::LoadIcon(m_hInstance, NULL);

  RegisterClassEx(&wcex);
}

wnd::Window::WindowClass::~WindowClass()
{
  UnregisterClass(getName(), m_hInstance);
}

wnd::Window::Window(int width, int height) : m_windowWidth(width), m_windowHeight(height)
{
  m_pKeyboard = std::make_unique<Keyboard>();
  m_pMouse    = std::make_unique<Mouse>();

  int ScreenWidth  = ::GetSystemMetrics(SM_CXSCREEN);
  int ScreenHeight = ::GetSystemMetrics(SM_CYSCREEN);

  RECT WindowRect = {0, 0, static_cast<LONG>(m_windowWidth), static_cast<LONG>(m_windowHeight)};
  ::AdjustWindowRect(&WindowRect, WS_OVERLAPPEDWINDOW, FALSE);

  int WindowWidth  = WindowRect.right - WindowRect.left;
  int WindowHeight = WindowRect.bottom - WindowRect.top;

  int WindowX = std::max<int>(0, (ScreenWidth - WindowWidth) / 2);
  int WindowY = std::max<int>(0, (ScreenHeight - WindowHeight) / 2);

  m_wndHandle = CreateWindowExA(
      0,
      WindowClass::getName(),
      getTitle().c_str(),
      WS_OVERLAPPEDWINDOW,
      WindowX,
      WindowY,
      WindowWidth,
      WindowHeight,
      nullptr,
      nullptr,
      WindowClass::getInstance(),
      this);

  assert(m_wndHandle && "Failed to create window");

  UpdateWindow(m_wndHandle);
  ShowWindow(m_wndHandle, SW_SHOW);
}

wnd::Window::~Window()
{
  if (m_wndHandle)
  {
    DestroyWindow(m_wndHandle);
    m_wndHandle = nullptr;
  }
}

std::string wnd::Window::getTitle()
{
  return m_titleName;
}

void wnd::Window::setTitle(std::string str)
{
  if (SetWindowText(m_wndHandle, str.c_str()) == 0)
    assert(m_wndHandle && "SET TITLE ERROR");
  m_titleName = str;
}

std::optional<int> wnd::Window::processMessages()
{
  MSG msg;
  while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
  {
    if (msg.message == WM_QUIT)
      return static_cast<int>(msg.wParam);

    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  return std::nullopt;
}

HWND wnd::Window::getHwnd() const
{
  return m_wndHandle;
}

int wnd::Window::windowWidth() const
{
  return m_windowWidth;
}

int wnd::Window::windowHeight() const
{
  return m_windowHeight;
}

HINSTANCE wnd::Window::getWindowInstance()
{
  return WindowClass::getInstance();
}

const CHAR* wnd::Window::getWindowName()
{
  return WindowClass::getName();
}

const wnd::Keyboard* wnd::Window::keyboard() const
{
  return m_pKeyboard.get();
}

const wnd::Mouse* wnd::Window::mouse() const
{
  return m_pMouse.get();
}

LRESULT wnd::Window::handleMsgSetup(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
  if (msg == WM_NCCREATE)
  {
    const CREATESTRUCTW* const pCreate = reinterpret_cast<CREATESTRUCTW*>(lParam);
    Window* const pWnd                 = static_cast<Window*>(pCreate->lpCreateParams);
    SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pWnd));
    SetWindowLongPtr(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Window::handleMsgThunk));
    return pWnd->handleMsg(hWnd, msg, wParam, lParam);
  }
  return DefWindowProc(hWnd, msg, wParam, lParam);
}

LRESULT wnd::Window::handleMsgThunk(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
  Window* const pWnd = reinterpret_cast<Window*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
  return pWnd->handleMsg(hWnd, msg, wParam, lParam);
}

LRESULT wnd::Window::handleMsg(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
  switch (msg)
  {
  case WM_CLOSE:
    PostQuitMessage(0);
    return 0;

  case WM_KILLFOCUS:
    m_pKeyboard->clearState();
    break;

  case WM_KEYDOWN:
  case WM_SYSKEYDOWN:
  {
    if (!(lParam & 0x40000000) || m_pKeyboard->isAutoRepeatEnabled())
    {
      m_pKeyboard->onKeyPressed(static_cast<unsigned char>(wParam));
    }
    break;
  }

  case WM_KEYUP:
  case WM_SYSKEYUP:
    m_pKeyboard->onKeyReleased(static_cast<unsigned char>(wParam));
    break;

  case WM_CHAR:
    m_pKeyboard->onChar(static_cast<unsigned char>(wParam));
    break;

  case WM_MOUSEMOVE:
  {
    POINTS pt = MAKEPOINTS(lParam);
    if (pt.x >= 0 && pt.x <= m_windowWidth && pt.y >= 0 && pt.y <= m_windowHeight)
    {
      m_pMouse->onMouseMove(pt.x, pt.y);

      if (!m_pMouse->isInWindow())
      {
        SetCapture(hWnd);
        m_pMouse->onMouseEnter();
      }
    }
    else
    {
      if (m_pMouse->isLeftPressed() || m_pMouse->isRightPressed())
      {
        m_pMouse->onMouseMove(pt.x, pt.y);
      }
      else
      {
        ReleaseCapture();
        m_pMouse->onMouseLeave();
      }
    }
    break;
  }

  case WM_LBUTTONDOWN:
    m_pMouse->onLeftIsPressed();
    break;

  case WM_LBUTTONUP:
    m_pMouse->onLeftIsReleased();
    break;

  case WM_RBUTTONDOWN:
    m_pMouse->onRightIsPressed();
    break;

  case WM_RBUTTONUP:
    m_pMouse->onRightIsReleased();
    break;

  case WM_MBUTTONDOWN:
    m_pMouse->onWheelIsPressed();
    break;

  case WM_MBUTTONUP:
    m_pMouse->onWheelIsReleased();
    break;

  case WM_MOUSEWHEEL:
  {
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    m_pMouse->onWheelDeta(delta);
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
    UINT newWidth  = static_cast<int>(clientRect.right - clientRect.left);
    UINT newHeight = static_cast<int>(clientRect.bottom - clientRect.top);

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