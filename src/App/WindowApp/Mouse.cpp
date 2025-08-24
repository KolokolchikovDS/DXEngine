#include "App/WindowApp/Mouse.hpp"

#include <Windows.h>

wnd::Mouse::Mouse()
{
}

Vec2 wnd::Mouse::getPosVec()
{
  return Vec2{static_cast<float>(m_x), static_cast<float>(m_y)};
}

int wnd::Mouse::getPosX() const
{
  return m_x;
}

int wnd::Mouse::getPosY() const
{
  return m_y;
}

bool wnd::Mouse::isInWindow() const
{
  return m_isInWindow;
}

bool wnd::Mouse::isLeftPressed() const
{
  return m_isLeftPressed;
}

bool wnd::Mouse::isRightPressed() const
{
  return m_isRightPressed;
}

bool wnd::Mouse::isWheelPressed() const
{
  return m_isWheelPressed;
}


wnd::Mouse::MouseEvent wnd::Mouse::read()
{
  if (m_buffer.size() > 0)
  {
    Mouse::MouseEvent e = m_buffer.front();
    m_buffer.pop();
    return e;
  }
  else
  {
    return Mouse::MouseEvent();
  }
}

bool wnd::Mouse::isEmpty()
{
  return m_buffer.empty();
}

void wnd::Mouse::flush()
{
  m_buffer = std::queue<MouseEvent>{};
}

int wnd::Mouse::curBufferSize() const
{
  return m_buffer.size();
}

int wnd::Mouse::maxBufferSize() const
{
  return m_bufferSize;
}

void wnd::Mouse::onMouseMove(int x_in, int y_in)
{
  m_x = x_in;
  m_y = y_in;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::Move, *this));
  trimBuffer();
}

void wnd::Mouse::onLeftIsPressed()
{
  m_isLeftPressed = true;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::LPress, *this));
  trimBuffer();
}

void wnd::Mouse::onLeftIsReleased()
{
  m_isLeftPressed = false;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::LRelease, *this));
  trimBuffer();
}

void wnd::Mouse::onRightIsPressed()
{
  m_isRightPressed = true;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::RPress, *this));
  trimBuffer();
}

void wnd::Mouse::onRightIsReleased()
{
  m_isRightPressed = false;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::RRelease, *this));
  trimBuffer();
}

void wnd::Mouse::onWheelIsPressed()
{
  m_isWheelPressed = true;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::MPress, *this));
  trimBuffer();
}

void wnd::Mouse::onWheelIsReleased()
{
  m_isWheelPressed = false;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::MRelease, *this));
  trimBuffer();
}

void wnd::Mouse::onWheelUp()
{
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::WheelUp, *this));
  trimBuffer();
}

void wnd::Mouse::onWheelDown()
{
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::WheelDown, *this));
  trimBuffer();
}

void wnd::Mouse::onMouseLeave()
{
  m_isInWindow = false;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::Leave, *this));
  trimBuffer();
}

void wnd::Mouse::onMouseEnter()
{
  m_isInWindow = true;
  m_buffer.push(Mouse::MouseEvent(MouseEvent::Type::Enter, *this));
  trimBuffer();
}

void wnd::Mouse::onWheelDeta(int delta)
{
  m_wheelDeltaCarry += delta;
  while (m_wheelDeltaCarry >= WHEEL_DELTA)
  {
    m_wheelDeltaCarry -= WHEEL_DELTA;
    onWheelUp();
  }
  while (m_wheelDeltaCarry <= -WHEEL_DELTA)
  {
    m_wheelDeltaCarry += WHEEL_DELTA;
    onWheelDown();
  }
}

void wnd::Mouse::trimBuffer()
{
  while (m_buffer.size() > m_bufferSize)
    m_buffer.pop();
}

Vec2 wnd::Mouse::MouseEvent::getPosVec() const
{
  return Vec2{static_cast<float>(m_x), static_cast<float>(m_y)};
};
