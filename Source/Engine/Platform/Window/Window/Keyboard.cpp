module Engine.Platform.Window.Keyboard;
import Engine.Foundation.CoreTypes;

bool wnd::CKeyboard::isKeyPressed(unsigned char keycode)
{
  return m_keyStates[keycode];
}

wnd::CKeyboard::CKeyboardEvent wnd::CKeyboard::readKey()
{
  if (m_keyBuffer.size() > 0)
  {
    CKeyboard::CKeyboardEvent e = m_keyBuffer.front();
    m_keyBuffer.pop();
    return e;
  }
  else
    return CKeyboard::CKeyboardEvent();
}

bool wnd::CKeyboard::isKeyEmpty() const
{
  return m_keyBuffer.empty();
}

void wnd::CKeyboard::flushKey()
{
  m_keyBuffer = Queue<CKeyboardEvent>{};
}

int32 wnd::CKeyboard::curKeyBufferSize() const
{
  return m_keyBuffer.size();
}

int32 wnd::CKeyboard::maxBufferSize() const
{
  return m_bufferSize;
}

char wnd::CKeyboard::readChar()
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

bool wnd::CKeyboard::isCharEmpty() const
{
  return m_charBuffer.empty();
}

void wnd::CKeyboard::flushChar()
{
  m_charBuffer = Queue<char>{};
}

void wnd::CKeyboard::flushAll()
{
  flushKey();
  flushChar();
}

int32 wnd::CKeyboard::curCharBufferSize() const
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
  m_keyStates[keycode] = false;
  m_keyBuffer.push(CKeyboard::CKeyboardEvent(CKeyboard::CKeyboardEvent::Type::Release, keycode));
  trimBuffer(m_keyBuffer);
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