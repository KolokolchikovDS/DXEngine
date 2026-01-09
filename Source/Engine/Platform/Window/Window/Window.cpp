module;
#define UNICODE
#define _UNICODE
#include "resource.h"
#include <Windows.h>
#include <cassert>
#include <comdef.h>
#include <dwmapi.h>
#include <optional>
#include <sstream>
#include <tchar.h>
#include <shellscalingapi.h>

module Engine.Platform.Window.WindowApp;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;

using namespace wnd;

namespace
{
#ifndef DWMWA_BORDER_COLOR
#  define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#  define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#  define DWMWA_TEXT_COLOR 36
#endif

  void logLastError(const wchar_t* where)
  {
    DWORD err = GetLastError();
    if (err != 0)
    {
      LPWSTR buf = nullptr;
      FormatMessageW(
          FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
          nullptr,
          err,
          MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
          (LPWSTR)&buf,
          0,
          nullptr);
      if (buf)
      {
        logError("{} failed. Win32 error {}: {}", where, static_cast<int>(err), buf);
        LocalFree(buf);
      }
      else
        logError("{} failed. Win32 error {}", where, static_cast<int>(err));
    }
    else
      logError("{} failed. GetLastError == 0", where);
  }

  void setCaptionColors(HWND hwnd, COLORREF captionColor, COLORREF textColor, COLORREF borderColor)
  {
    if (!hwnd)
      return;
    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &captionColor, sizeof(captionColor));
    DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &textColor, sizeof(textColor));
    DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &borderColor, sizeof(borderColor));
  }

  RECT computeWindowRectForClient(POINT monitorOrigin, SIZE clientSize, DWORD style, DWORD exStyle, UINT dpi)
  {
    RECT rc = {0, 0, clientSize.cx, clientSize.cy};

    if (dpi != 0 && AdjustWindowRectExForDpi(&rc, style, FALSE, exStyle, dpi))
      AdjustWindowRectExForDpi(&rc, style, FALSE, exStyle, dpi);
    else
      AdjustWindowRectEx(&rc, style, FALSE, exStyle);

    const LONG width  = rc.right - rc.left;
    const LONG height = rc.bottom - rc.top;

    rc.left   = monitorOrigin.x - width / 2;
    rc.top    = monitorOrigin.y - height / 2;
    rc.right  = rc.left + width;
    rc.bottom = rc.top + height;

    return rc;
  }

  MONITORINFOEX getMonitorInfoForPoint(POINT pt)
  {
    MONITORINFOEX mi{};
    mi.cbSize     = sizeof(mi);
    HMONITOR hmon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
    GetMonitorInfo(hmon, &mi);
    return mi;
  }
}

ATOM CWindow::ensureWindowClass(HINSTANCE hInstance, const wchar_t* className) noexcept
{
  if (s_classRefCount > 0)
  {
    ++s_classRefCount;
    return 1;
  }

  WNDCLASSEXW wcex{};
  wcex.cbSize        = sizeof(WNDCLASSEXW);
  wcex.style         = CS_HREDRAW | CS_VREDRAW;
  wcex.lpfnWndProc   = &CWindow::handleMsgSetup;
  wcex.cbClsExtra    = 0;
  wcex.cbWndExtra    = 0;
  wcex.hInstance     = hInstance;
  wcex.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
  wcex.hbrBackground = nullptr;
  wcex.lpszMenuName  = nullptr;
  wcex.lpszClassName = className;
  wcex.hIcon         = static_cast<HICON>(::LoadImageW(
      hInstance,
      MAKEINTRESOURCEW(IDI_APP_ICON),
      IMAGE_ICON,
      0,
      0,
      LR_DEFAULTSIZE | LR_DEFAULTCOLOR));
  wcex.hIconSm = static_cast<HICON>(::LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));

  ATOM atom = RegisterClassExW(&wcex);
  if (atom == 0)
  {
    ::logLastError(L"RegisterClassExW");
    return 0;
  }

  ++s_classRefCount;
  logInfo("Window class registered");
  return atom;
}

void CWindow::releaseWindowClass(HINSTANCE hInstance, const wchar_t* className) noexcept
{
  if (s_classRefCount <= 0)
    return;

  --s_classRefCount;
  if (s_classRefCount == 0)
  {
    if (!UnregisterClassW(className, hInstance))
      ::logLastError(L"UnregisterClassW");
    else
      logInfo("Window class unregistered");
  }
}

CWindow::CWindow(const SWindowParams& params)
  : m_windowParams(params)
{
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

  m_hInstance = GetModuleHandleW(nullptr);
  if (!m_hInstance)
  {
    ::logLastError(L"GetModuleHandleW");
    assert(false && "Failed to get module handle");
  }

  ATOM atom = ensureWindowClass(m_hInstance, m_windowParams.classId);

  if (atom == 0)
  {
    logError("Failed to register window class");
    return;
  }

  POINT pt{};
  GetCursorPos(&pt);
  HMONITOR hMon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);

  UINT dpiX = 96, dpiY = 96;
  if (FAILED(GetDpiForMonitor(hMon, MDT_EFFECTIVE_DPI, &dpiX, &dpiY)))
    dpiX = dpiY = GetDpiForSystem();


  m_dpiX = dpiX;
  m_dpiY = dpiY;

  MONITORINFOEX mon = getMonitorInfoForPoint(pt);

  DWORD style   = WS_OVERLAPPEDWINDOW;
  DWORD exStyle = 0;
  int showCmd   = SW_SHOW;
  int winX      = 0, winY = 0, winW = 0, winH = 0;

  if (m_windowParams.isFullScreen)
  {
    if (m_windowParams.isBorderless)
    {
      style   = WS_POPUP;
      exStyle = WS_EX_APPWINDOW;

      const RECT& r = mon.rcMonitor;
      winX          = r.left;
      winY          = r.top;
      winW          = r.right - r.left;
      winH          = r.bottom - r.top;
    }
    else
    {
      style            = WS_OVERLAPPEDWINDOW;
      showCmd          = SW_MAXIMIZE;
      const RECT& work = mon.rcWork;
      winX             = work.left;
      winY             = work.top;
      winW             = work.right - work.left;
      winH             = work.bottom - work.top;
    }
  }
  else
  {
    if (m_windowParams.isBorderless)
      style = WS_POPUP;
    else
      style = WS_OVERLAPPEDWINDOW;

    LONG desiredClientW = m_windowParams.windowWidth > 0 ? m_windowParams.windowWidth : 1280;
    LONG desiredClientH = m_windowParams.windowHeight > 0 ? m_windowParams.windowHeight : 720;

    RECT outer = {0, 0, desiredClientW, desiredClientH};

    if (!AdjustWindowRectExForDpi(&outer, style, FALSE, exStyle, dpiX))
      AdjustWindowRectEx(&outer, style, FALSE, exStyle);

    winW = outer.right - outer.left;
    winH = outer.bottom - outer.top;

    const RECT& work = mon.rcWork;
    const int workW  = work.right - work.left;
    const int workH  = work.bottom - work.top;

    winX = work.left + (workW - winW) / 2;
    winY = work.top + (workH - winH) / 2;

    if (winX < work.left)
      winX = work.left;
    if (winY < work.top)
      winY = work.top;
    if (winX + winW > work.right)
      winX = work.right - winW;
    if (winY + winH > work.bottom)
      winY = work.bottom - winH;
  }

  m_wndHandle = CreateWindowExW(
      exStyle,
      m_windowParams.classId,
      m_windowParams.titleName,
      style,
      winX,
      winY,
      winW,
      winH,
      nullptr,
      nullptr,
      m_hInstance,
      this
      );

  if (!m_wndHandle)
  {
    ::logLastError(L"CreateWindowExW");
    assert(false && "Failed to create window");
    return;
  }

  ::setCaptionColors(m_wndHandle, RGB(45, 45, 45), RGB(200, 200, 220), RGB(92, 92, 132));

  ShowWindow(m_wndHandle, showCmd);
  UpdateWindow(m_wndHandle);

  RECT cr{};
  GetClientRect(m_wndHandle, &cr);
  m_windowParams.windowWidth  = cr.right - cr.left;
  m_windowParams.windowHeight = cr.bottom - cr.top;

  logInfo(
      "Window created. Client Size: ",
      m_windowParams.windowWidth,
      "x",
      m_windowParams.windowHeight,
      ", DPI: ",
      m_dpiX);
}

CWindow::~CWindow()
{
  if (m_wndHandle)
  {
    if (!DestroyWindow(m_wndHandle))
      ::logLastError(L"DestroyWindow");
    m_wndHandle = nullptr;
  }
  releaseWindowClass(m_hInstance, m_windowParams.classId);
}

const wchar_t* CWindow::getTitle() const noexcept
{
  return m_windowParams.titleName;
}

void CWindow::setTitle(const wchar_t* name)
{
  if (m_wndHandle == nullptr)
    return;

  if (SetWindowTextW(m_wndHandle, name) == 0)
  {
    ::logLastError(L"SetWindowTextW");
    return;
  }
  m_windowParams.titleName = name;
}

std::optional<int32> CWindow::processMessages()
{
  MSG msg{};
  while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
  {
    if (msg.message == WM_QUIT)
      return static_cast<int32>(msg.wParam);

    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return std::nullopt;
}

HWND CWindow::getHwnd() const noexcept
{
  return m_wndHandle;
}

int32 CWindow::windowWidth() const noexcept
{
  return m_windowParams.windowWidth;
}

int32 CWindow::windowHeight() const noexcept
{
  return m_windowParams.windowHeight;
}

HINSTANCE CWindow::getWindowInstance() const noexcept
{
  return m_hInstance;
}

const wchar_t* CWindow::getWindowName() const noexcept
{
  return m_windowParams.classId;
}

const CKeyboard& CWindow::keyboard() const noexcept
{
  return m_keyboard;
}

const CMouse& CWindow::mouse() const noexcept
{
  return m_mouse;
}

const SWindowParams& wnd::CWindow::windowParams() const noexcept
{
  return m_windowParams;
}

bool wnd::CWindow::isFullScreen() const noexcept
{
  return m_windowParams.isFullScreen;
}

LRESULT CALLBACK CWindow::handleMsgSetup(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
  if (msg == WM_NCCREATE)
  {
    const CREATESTRUCTW* pCreate = reinterpret_cast<CREATESTRUCTW*>(lParam);
    auto const pWnd              = static_cast<CWindow*>(pCreate->lpCreateParams);
    if (!pWnd)
      return DefWindowProcW(hWnd, msg, wParam, lParam);

    SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pWnd));
    SetWindowLongPtrW(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&CWindow::handleMsgThunk));
    return pWnd->handleMsg(hWnd, msg, wParam, lParam);
  }
  return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT CALLBACK CWindow::handleMsgThunk(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
  auto const pWnd = reinterpret_cast<CWindow*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
  if (!pWnd)
    return DefWindowProcW(hWnd, msg, wParam, lParam);
  return pWnd->handleMsg(hWnd, msg, wParam, lParam);
}

LRESULT CWindow::handleMsg(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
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
    const auto code = static_cast<unsigned char>(wParam & 0xFF);
    m_keyboard.onKeyPressed(code);
    break;
  }

  case WM_KEYUP:
  case WM_SYSKEYUP:
  {
    const auto code = static_cast<unsigned char>(wParam & 0xFF);
    m_keyboard.onKeyReleased(code);
    break;
  }

  case WM_CHAR:
  {
    const auto ch = static_cast<unsigned char>(wParam & 0xFF);
    m_keyboard.onChar(static_cast<char>(ch));
    break;
  }

  case WM_MOUSEMOVE:
  {
    const POINTS pt     = MAKEPOINTS(lParam);
    const bool inClient = (pt.x >= 0 && pt.x < m_windowParams.windowWidth && pt.y >= 0 && pt.y < m_windowParams.windowHeight);

    if (inClient)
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
        if (m_mouse.isInWindow())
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
    const int32 delta = GET_WHEEL_DELTA_WPARAM(wParam);
    m_mouse.onWheelDelta(delta);
    break;
  }

  case WM_ACTIVATE:
  {
    if (LOWORD(wParam) == WA_INACTIVE)
      getEventStorage().OnPauseApp.invokeAll();
    else
      getEventStorage().OnResumeApp.invokeAll();
    break;
  }

  case WM_ENTERSIZEMOVE:
  {
    m_inSizeMove = true;
    getEventStorage().OnPauseApp.invokeAll();
    return 0;
  }

  case WM_EXITSIZEMOVE:
  {
    m_inSizeMove = false;

    RECT rc{};
    if (GetClientRect(hWnd, &rc))
    {
      const int newW = rc.right - rc.left;
      const int newH = rc.bottom - rc.top;

      const bool changed = (newW != m_windowParams.windowWidth) || (newH != m_windowParams.windowHeight);

      m_windowParams.windowWidth  = newW;
      m_windowParams.windowHeight = newH;

      if (changed && newW > 0 && newH > 0)
        getEventStorage().OnMainWindowResized.invokeAll(newW, newH);
    }

    getEventStorage().OnResumeApp.invokeAll();
    return 0;
  }

  case WM_DPICHANGED:
  {
    m_dpiX = LOWORD(wParam);
    m_dpiY = HIWORD(wParam);

    const RECT* const prcNewWindow = reinterpret_cast<RECT*>(lParam);
    SetWindowPos(
        hWnd,
        nullptr,
        prcNewWindow->left,
        prcNewWindow->top,
        prcNewWindow->right - prcNewWindow->left,
        prcNewWindow->bottom - prcNewWindow->top,
        SWP_NOZORDER | SWP_NOACTIVATE);

    return 0;
  }

  case WM_SIZE:
  {
    const UINT type = static_cast<UINT>(wParam);
    const int newW  = LOWORD(lParam);
    const int newH  = HIWORD(lParam);

    if (type == SIZE_MINIMIZED)
    {
      if (!m_minimized)
      {
        m_minimized = true;
        getEventStorage().OnPauseApp.invokeAll();
      }
      return 0;
    }
    else
    {
      const bool wasMinimized = m_minimized;
      m_minimized             = false;
      if (wasMinimized)
      {
        getEventStorage().OnResumeApp.invokeAll();
      }
    }

    const bool changed = (newW != m_windowParams.windowWidth) || (newH != m_windowParams.windowHeight);

    if (!changed || newW <= 0 || newH <= 0)
      return 0;

    if (m_inSizeMove)
    {
      m_pendingSize = POINT{newW, newH};
    }
    else
    {
      m_windowParams.windowWidth  = newW;
      m_windowParams.windowHeight = newH;
      getEventStorage().OnMainWindowResized.invokeAll(newW, newH);
    }

    return 0;
  }

  default:
    m_mouse.onWheelAtRest();
    break;
  }

  return DefWindowProcW(hWnd, msg, wParam, lParam);
}