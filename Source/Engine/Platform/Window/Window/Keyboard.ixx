export module Engine.Platform.Window.Keyboard;
import Engine.Foundation.CoreTypes;
import <queue>;
import <bitset>;
import <optional>;

namespace wnd
{
  export class CKeyboard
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

    bool isKeyPressed(unsigned char keycode) const noexcept;
    [[nodiscard]] std::optional<CKeyboardEvent> readKey();
    bool isKeyEmpty() const;
    void flushKey();
    size_t curKeyBufferSize() const;
    size_t maxBufferSize() const;

    [[nodiscard]] std::optional<char> readChar();
    bool isCharEmpty() const;
    void flushChar();
    void flushAll();
    size_t curCharBufferSize() const;

    void enableAutoRepeat();
    void disableAutoRepeat();
    bool isAutoRepeatEnabled() const;

    void onKeyPressed(unsigned char keycode);
    void onKeyReleased(unsigned char keycode);
    void onChar(char character);

    void clearState();

    template <typename T>
    static void trimBuffer(FQueue<T>& buffer)
    {
      while (buffer.size() > m_bufferSize)
        buffer.pop();
    }

  private:
    static constexpr size_t m_numKeys    = 256;
    static constexpr size_t m_bufferSize = 16;
    FBitset<m_numKeys> m_keyStates;
    FQueue<CKeyboardEvent> m_keyBuffer;
    FQueue<char> m_charBuffer;
    bool m_isAutorepeatEnabled = false;
  };
}