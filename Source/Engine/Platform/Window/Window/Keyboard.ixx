export module Engine.Platform.Window.Keyboard;
import <queue>;
import <bitset>;

export namespace wnd
{
  class CKeyboard
  {
  public:
    class CKeyboardEvent
    {
    public:
      enum class Type
      {
        Press,
        Release,
        Invalid
      };

      CKeyboardEvent()
        : m_type{Type::Invalid},
          m_code{0u}
      {
      }

      CKeyboardEvent(Type type, unsigned char code)
        : m_type(type),
          m_code(code)
      {
      }

      bool isPress() const { return m_type == Type::Press; }
      bool isRelease() const { return m_type == Type::Release; }
      bool isInvalid() const { return m_type == Type::Invalid; }
      unsigned char getCode() const { return m_code; }

    private:
      Type m_type;
      unsigned char m_code;
    }; // class KeyboardEvent

    bool isKeyPressed(unsigned char keycode);
    CKeyboardEvent readKey();
    bool isKeyEmpty() const;
    void flushKey();
    int curKeyBufferSize() const;
    int maxBufferSize() const;

    char readChar();
    bool isCharEmpty() const;
    void flushChar();
    void flushAll();
    int curCharBufferSize() const;

    void enableAutoRepeat();
    void disableAutoRepeat();
    bool isAutoRepeatEnabled() const;

    void onKeyPressed(unsigned char keycode);
    void onKeyReleased(unsigned char keycode);
    void onChar(char character);

    void clearState();

    template <typename T>
    static void trimBuffer(std::queue<T>& buffer)
    {
      while (buffer.size() > m_bufferSize)
        buffer.pop();
    }

  private:
    static constexpr int m_numKeys    = 256;
    static constexpr int m_bufferSize = 16;
    std::bitset<m_numKeys> m_keyStates;
    std::queue<CKeyboardEvent> m_keyBuffer;
    std::queue<char> m_charBuffer;
    bool m_isAutorepeatEnabled = false;
  }; // class Keyboard
} // namespace wnd