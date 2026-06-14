module;
#include <optional>
module Engine.Platform.Window.Keyboard;
import Engine.Foundation.CoreTypes;

bool wnd::CKeyboard::isKeyPressed(unsigned char keycode) const noexcept
{
  if (keycode >= m_numKeys)
    return false;
  return m_keyStates[keycode];
}

std::optional<wnd::CKeyboard::CKeyboardEvent> wnd::CKeyboard::readKey()
{
  if (m_keyBuffer.empty())
    return std::nullopt;
  auto e = std::move(m_keyBuffer.front());
  m_keyBuffer.pop();
  return e;
}

bool wnd::CKeyboard::isKeyEmpty() const
{
  return m_keyBuffer.empty();
}

void wnd::CKeyboard::flushKey()
{
  m_keyBuffer = FQueue<CKeyboardEvent>{};
}

size_t wnd::CKeyboard::curKeyBufferSize() const
{
  return m_keyBuffer.size();
}

size_t wnd::CKeyboard::maxBufferSize() const
{
  return m_bufferSize;
}

std::optional<char> wnd::CKeyboard::readChar()
{
  if (m_charBuffer.empty())
    return std::nullopt;
  char c = m_charBuffer.front();
  m_charBuffer.pop();
  return c;
}

bool wnd::CKeyboard::isCharEmpty() const
{
  return m_charBuffer.empty();
}

void wnd::CKeyboard::flushChar()
{
  m_charBuffer = FQueue<char>{};
}

void wnd::CKeyboard::flushAll()
{
  flushKey();
  flushChar();
}

size_t wnd::CKeyboard::curCharBufferSize() const
{
  return m_charBuffer.size();
}

void wnd::CKeyboard::enableAutoRepeat()
{
  m_isAutorepeatEnabled = true;
}

void wnd::CKeyboard::disableAutoRepeat()
{
  m_isAutorepeatEnabled = false;
}

bool wnd::CKeyboard::isAutoRepeatEnabled() const
{
  return m_isAutorepeatEnabled;
}

void wnd::CKeyboard::onKeyPressed(unsigned char keycode)
{
  if (!m_isAutorepeatEnabled && m_keyStates[keycode])
    return;

  if (m_keyStates[keycode])
  {
    if (m_isAutorepeatEnabled)
      m_keyBuffer.push(CKeyboard::CKeyboardEvent(CKeyboard::CKeyboardEvent::Type::Press, keycode));
  }
  else
  {
    m_keyStates[keycode] = true;
    m_keyBuffer.push(CKeyboard::CKeyboardEvent(CKeyboard::CKeyboardEvent::Type::Press, keycode));
  }
  trimBuffer(m_keyBuffer);
}

void wnd::CKeyboard::onKeyReleased(unsigned char keycode)
{
  if (m_keyStates[keycode])
  {
    m_keyStates[keycode] = false;
    m_keyBuffer.push(CKeyboard::CKeyboardEvent(CKeyboard::CKeyboardEvent::Type::Release, keycode));
    trimBuffer(m_keyBuffer);
  }
}

void wnd::CKeyboard::onChar(char character)
{
  m_charBuffer.push(character);
  trimBuffer(m_charBuffer);
}

void wnd::CKeyboard::clearState()
{
  m_keyStates.reset();
  flushAll();
}