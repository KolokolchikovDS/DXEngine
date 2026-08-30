module Engine.Platform.Window.Mouse;
import Engine.Foundation.CoreTypes;

Vec2 wnd::CMouse::getPosVec() const noexcept
{
  return m_pos;
}

float wnd::CMouse::getPosX() const noexcept
{
  return m_pos.x();
}

float wnd::CMouse::getPosY() const noexcept
{
  return m_pos.y();
}

bool wnd::CMouse::isInWindow() const noexcept
{
  return m_isInWindow;
}

bool wnd::CMouse::isLeftPressed() const noexcept
{
  return m_isLeftPressed;
}

bool wnd::CMouse::isRightPressed() const noexcept
{
  return m_isRightPressed;
}

bool wnd::CMouse::isWheelPressed() const noexcept
{
  return m_isWheelPressed;
}

int32 wnd::CMouse::wheelDelta() const noexcept
{
  return m_wheelDeltaCarry;
}

bool wnd::CMouse::isWheelRotated() const noexcept
{
  return !m_isWheelRest;
}

wnd::CMouse::CMouseEvent wnd::CMouse::read()
{
  if (m_buffer.size() > 0)
  {
    CMouse::CMouseEvent mouseEvent = m_buffer.front();
    m_buffer.pop();
    return mouseEvent;
  }
  else
    return CMouse::CMouseEvent();
}

bool wnd::CMouse::isEmpty() const noexcept
{
  return m_buffer.empty();
}

void wnd::CMouse::flush()
{
  m_buffer = FQueue<CMouseEvent>{};
}

size_t wnd::CMouse::curBufferSize() const noexcept
{
  return m_buffer.size();
}

size_t wnd::CMouse::maxBufferSize() const noexcept
{
  return c_bufferSize;
}

void wnd::CMouse::onMouseMove(int32 x_in, int32 y_in)
{
  m_pos.x() = static_cast<float>(x_in);
  m_pos.y() = static_cast<float>(y_in);
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::Move, *this));
  trimBuffer();
}

void wnd::CMouse::onLeftIsPressed()
{
  m_isLeftPressed = true;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::LPress, *this));
  trimBuffer();
}

void wnd::CMouse::onLeftIsReleased()
{
  m_isLeftPressed = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::LRelease, *this));
  trimBuffer();
}

void wnd::CMouse::onRightIsPressed()
{
  m_isRightPressed = true;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::RPress, *this));
  trimBuffer();
}

void wnd::CMouse::onRightIsReleased()
{
  m_isRightPressed = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::RRelease, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelIsPressed()
{
  m_isWheelPressed = true;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::MPress, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelIsReleased()
{
  m_isWheelPressed = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::MRelease, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelUp()
{
  m_isWheelRest = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::WheelUp, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelDown()
{
  m_isWheelRest = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::WheelDown, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelAtRest()
{
  m_isWheelRest = true;
}

void wnd::CMouse::onMouseLeave()
{
  m_isInWindow = false;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::Leave, *this));
  trimBuffer();
}

void wnd::CMouse::onMouseEnter()
{
  m_isInWindow = true;
  m_buffer.push(CMouse::CMouseEvent(CMouseEvent::EType::Enter, *this));
  trimBuffer();
}

void wnd::CMouse::onWheelDelta(int32 delta)
{
  m_wheelDeltaCarry += delta;
  while (m_wheelDeltaCarry >= c_wheelDelta)
  {
    m_wheelDeltaCarry -= c_wheelDelta;
    onWheelUp();
  }
  while (m_wheelDeltaCarry <= -c_wheelDelta)
  {
    m_wheelDeltaCarry += c_wheelDelta;
    onWheelDown();
  }
}

void wnd::CMouse::trimBuffer()
{
  while (m_buffer.size() > c_bufferSize)
    m_buffer.pop();
}
