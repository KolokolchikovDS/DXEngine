module;
#include <Windows.h>

module Engine.Platform.Window.Mouse;
import Engine.Foundation.CoreTypes;

Vec2 wnd::CMouse::getPosVec() const
{
  return m_pos;
}

float wnd::CMouse::getPosX() const
{
  return m_pos.x();
}

float wnd::CMouse::getPosY() const
{
  return m_pos.y();
}

bool wnd::CMouse::isInWindow() const
{
  return m_isInWindow;
}

bool wnd::CMouse::isLeftPressed() const
{
  return m_isLeftPressed;
}

bool wnd::CMouse::isRightPressed() const
{
  return m_isRightPressed;
}

bool wnd::CMouse::isWheelPressed() const
{
  return m_isWheelPressed;
}

wnd::CMouse::CMouseEvent wnd::CMouse::read()
{
  if (m_buffer.size() > 0)
  {
    CMouse::CMouseEvent e = m_buffer.front();
    m_buffer.pop();
    return e;
  }
  else
    return CMouse::CMouseEvent();
}

bool wnd::CMouse::isEmpty() const
{
  return m_buffer.empty();
}

void wnd::CMouse::flush()
{
  m_buffer = Queue<CMouseEvent>{};
}

int32 wnd::CMouse::curBufferSize() const
{
  return m_buffer.size();
}

int32 wnd::CMouse::maxBufferSize() const
{
  return m_bufferSize;
}

void wnd::CMouse::onMouseMove(int32 x_in, int32 y_in)
{
  m_pos.x() = static_cast<float>(x_in);
  m_pos.y() = static_cast<float>(y_in);
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::Move, *this));
  trimBuffer();
}

void wnd::CMouse::onLeftIsPressed()
{
  m_isLeftPressed = true;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::LPress, *this));
  trimBuffer();
}

void wnd::CMouse::onLeftIsReleased()
{
  m_isLeftPressed = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::LRelease, *this));
  trimBuffer();
}

void wnd::CMouse::onRightIsPressed()
{
  m_isRightPressed = true;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::RPress, *this));
  trimBuffer();
}

void wnd::CMouse::onRightIsReleased()
{
  m_isRightPressed = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::RRelease, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelIsPressed()
{
  m_isWheelPressed = true;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::MPress, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelIsReleased()
{
  m_isWheelPressed = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::MRelease, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelUp()
{
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::WheelUp, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelDown()
{
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::WheelDown, *this));
  trimBuffer();
}

void wnd::CMouse::onMouseLeave()
{
  m_isInWindow = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::Leave, *this));
  trimBuffer();
}

void wnd::CMouse::onMouseEnter()
{
  m_isInWindow = true;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::Type::Enter, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelDelta(int32 delta)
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

void wnd::CMouse::trimBuffer()
{
  while (m_buffer.size() > m_bufferSize)
    m_buffer.pop();
}

Vec2 wnd::CMouse::CMouseEvent::getPosVec() const
{
  return m_pos;
};