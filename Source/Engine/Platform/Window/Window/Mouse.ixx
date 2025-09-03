export module Engine.Platform.Window.Mouse;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import <queue>;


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

      CMouseEvent()
      {
      }

      CMouseEvent(Type type, const CMouse& parent)
        : m_type{type},
          m_pos{parent.m_pos},
          m_isLeftPressed{parent.m_isLeftPressed},
          m_isRightPressed{parent.m_isRightPressed}
      {
      }

      Type getType() const { return m_type; }
      Vec2 getPosVec() const;
      float getPosX() const { return m_pos.x(); }
      float getPosY() const { return m_pos.y(); }
      bool isLeftPressedE() const { return m_isLeftPressed; }
      bool isRightPressedE() const { return m_isRightPressed; }

    private:
      Type m_type = Type::Invalid;
      Vec2 m_pos{};
      bool m_isLeftPressed  = false;
      bool m_isRightPressed = false;
    }; // class MouseEvent

  public:
    CMouse() = default;
    Vec2 getPosVec() const;
    float getPosX() const;
    float getPosY() const;
    bool isInWindow() const;
    bool isLeftPressed() const;
    bool isRightPressed() const;
    bool isWheelPressed() const;
    CMouse::CMouseEvent read();
    bool isEmpty() const;
    void flush();
    int32 curBufferSize() const;
    int32 maxBufferSize() const;

    void onMouseMove(int32 x_in, int32 y_in);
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
    void onWheelDelta(int32 delta);
    void trimBuffer();

  private:
    static constexpr int32 m_bufferSize = 16u;
    Vec2 m_pos{};
    bool m_isLeftPressed  = false;
    bool m_isRightPressed = false;
    bool m_isWheelPressed = false;
    bool m_isInWindow     = false;
    int32 m_wheelDeltaCarry = 0;
    Queue<CMouseEvent> m_buffer{};
  }; // class Mouse
} // namespace wnd