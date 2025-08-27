module;
#include <queue>

export module Mouse;
import Math;


export namespace wnd
{
  class CMouse
  {
  public:
    class CMouseEvent
    {
    public:
      enum class Type
      {
        LPress,
        LRelease,
        RPress,
        RRelease,
        WheelUp,
        WheelDown,
        Move,
        Enter,
        Leave,
        Invalid,
        MPress,
        MRelease
      };

      CMouseEvent() {}

      CMouseEvent(Type type, CMouse& parent)
        : m_type{type},
          m_x{parent.m_x},
          m_y{parent.m_y},
          m_isLeftPressed{parent.m_isLeftPressed},
          m_isRightPressed{parent.m_isRightPressed}
      {
      }
      Type getType() const { return m_type; }
      Vec2 getPosVec() const;
      int getPosX() const { return m_x; }
      int getPosY() const { return m_y; }
      bool isLeftPressedE() const { return m_isLeftPressed; }
      bool isRightPressedE() const { return m_isRightPressed; }

    private:
      Type m_type           = Type::Invalid;
      int m_x               = 0;
      int m_y               = 0;
      bool m_isLeftPressed  = false;
      bool m_isRightPressed = false;

    }; // class MouseEvent

  public:
    CMouse() = default;
    Vec2 getPosVec();
    int getPosX() const;
    int getPosY() const;
    bool isInWindow() const;
    bool isLeftPressed() const;
    bool isRightPressed() const;
    bool isWheelPressed() const;
    CMouse::CMouseEvent read();
    bool isEmpty();
    void flush();
    int curBufferSize() const;
    int maxBufferSize() const;

    void onMouseMove(int x_in, int y_in);
    void onLeftIsPressed();
    void onLeftIsReleased();
    void onRightIsPressed();
    void onRightIsReleased();
    void onWheelIsPressed();
    void onWheelIsReleased();
    void onWheelUp();
    void onWheelDown();
    void onMouseLeave();
    void onMouseEnter();
    void onWheelDeta(int delta);
    void trimBuffer();

  private:
    static constexpr int m_bufferSize = 16u;
    int m_x                           = 0;
    int m_y                           = 0;
    bool m_isLeftPressed              = false;
    bool m_isRightPressed             = false;
    bool m_isWheelPressed             = false;
    bool m_isInWindow                 = false;
    int m_wheelDeltaCarry             = 0;
    std::queue<CMouseEvent> m_buffer{};

  }; // class Mouse

} // namespace wnd