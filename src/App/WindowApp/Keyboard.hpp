#pragma once
#include <bitset>
#include <queue>


namespace wnd
{
  class Keyboard
  {
    friend class Window;

  public:
    class KeyboardEvent
    {
    public:
      enum class Type
      {
        Press,
        Release,
        Invalid
      };

      KeyboardEvent() : m_type{Type::Invalid}, m_code{0u} {}
      KeyboardEvent(Type type, unsigned char code) : m_type(type), m_code(code) {}

      bool isPress() { return m_type == Type::Press; }
      bool isRelease() { return m_type == Type::Release; }
      bool isInvalid() { return m_type == Type::Invalid; }
      unsigned char getCode() { return m_code; }

    private:
      Type m_type;
      unsigned char m_code;

    }; // class KeyboardEvent

    // keyevent handle
    bool isKeyPressed(unsigned char keycode);
    KeyboardEvent readKey();
    bool isKeyEmpty();
    void flushKey();

    // char handle
    char readChar();
    bool isCharEmpty();
    void flushChar();
    void flushAll();

    // autorepeat control
    void enableAutoRepeat();
    void disableAutoRepeat();
    bool isAutoRepeatEnabled();

  private:
    // window side
    void onKeyPressed(unsigned char keycode);
    void onKeyReleased(unsigned char keycode);
    void onChar(char character);

    void clearState();

    template <typename T>
    static void trimBuffer(std::queue<T> buffer)
    {
      while (buffer.size() > m_bufferSize)
        buffer.pop();
    }

  private:
    static constexpr int m_numKeys    = 256;
    static constexpr int m_bufferSize = 16;
    std::bitset<m_numKeys> m_keyStates;
    std::queue<KeyboardEvent> m_keyBuffer;
    std::queue<char> m_charBuffer;
    bool m_isAutorepeatEnabled = false;

  }; // class Keyboard

} // namespace wnd