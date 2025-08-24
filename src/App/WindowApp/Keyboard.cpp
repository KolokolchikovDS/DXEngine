#include "App/WindowApp/Keyboard.hpp"

bool wnd::Keyboard::isKeyPressed(unsigned char keycode)
{
  return m_keyStates[keycode];
}

wnd::Keyboard::KeyboardEvent wnd::Keyboard::readKey()
{
  if (m_keyBuffer.size() > 0)
  {
    Keyboard::KeyboardEvent e = m_keyBuffer.front();
    m_keyBuffer.pop();
    return e;
  }
  else
    return Keyboard::KeyboardEvent();
}

bool wnd::Keyboard::isKeyEmpty()
{
  return m_keyBuffer.empty();
}

void wnd::Keyboard::flushKey()
{
  m_keyBuffer = std::queue<KeyboardEvent>{};
}

int wnd::Keyboard::curKeyBufferSize() const
{
  return m_keyBuffer.size();
}

int wnd::Keyboard::maxBufferSize() const
{
  return m_bufferSize;
}

char wnd::Keyboard::readChar()
{
  if (m_charBuffer.size() > 0)
  {
    char c = m_charBuffer.front();
    m_charBuffer.pop();
    return c;
  }
  else
    return 0;
}

bool wnd::Keyboard::isCharEmpty()
{
  return m_charBuffer.empty();
}

void wnd::Keyboard::flushChar()
{
  m_charBuffer = std::queue<char>{};
}

void wnd::Keyboard::flushAll()
{
  flushKey();
  flushChar();
}

int wnd::Keyboard::curCharBufferSize() const
{
  return m_charBuffer.size();
}

void wnd::Keyboard::enableAutoRepeat()
{
  m_isAutorepeatEnabled = true;
}

void wnd::Keyboard::disableAutoRepeat()
{
  m_isAutorepeatEnabled = false;
}

bool wnd::Keyboard::isAutoRepeatEnabled()
{
  return m_isAutorepeatEnabled;
}

void wnd::Keyboard::onKeyPressed(unsigned char keycode)
{
  if (!m_isAutorepeatEnabled && m_keyStates[keycode])
    return; 
  
  if (m_keyStates[keycode])
  {
    if (m_isAutorepeatEnabled)
      m_keyBuffer.push(Keyboard::KeyboardEvent(Keyboard::KeyboardEvent::Type::Press, keycode));
  }
  else
  {
    m_keyStates[keycode] = true;
    m_keyBuffer.push(Keyboard::KeyboardEvent(Keyboard::KeyboardEvent::Type::Press, keycode));
  }
  trimBuffer(m_keyBuffer);
}

void wnd::Keyboard::onKeyReleased(unsigned char keycode)
{
  m_keyStates[keycode] = false;
  m_keyBuffer.push(Keyboard::KeyboardEvent(Keyboard::KeyboardEvent::Type::Release, keycode));
  trimBuffer(m_keyBuffer);
}

void wnd::Keyboard::onChar(char character)
{
  m_charBuffer.push(character);
  trimBuffer(m_charBuffer);
}

void wnd::Keyboard::clearState()
{
  m_keyStates.reset();
  flushAll();
}
