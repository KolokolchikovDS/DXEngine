export module Engine.Platform.Window.Mouse;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import <queue>;


namespace wnd
{
  export class CMouse
  {
  public:
    class CMouseEvent
    {
    public:
      enum class EType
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

      CMouseEvent(EType type, const CMouse& parent)
        : m_type{type},
          m_pos{parent.m_pos},
          m_isLeftPressed{parent.m_isLeftPressed},
          m_isRightPressed{parent.m_isRightPressed},
          m_isWheelPressed{parent.m_isWheelPressed}
      {
      }

      EType getType() const noexcept { return m_type; }
      Vec2 getPosVec() const noexcept { return m_pos; }
      float getPosX() const noexcept { return m_pos.x(); }
      float getPosY() const noexcept { return m_pos.y(); }
      bool isLeftPressed() const noexcept { return m_isLeftPressed; }
      bool isRightPressed() const noexcept { return m_isRightPressed; }
      bool isWheelPressed() const noexcept { return m_isWheelPressed; }

    private:
      EType m_type = EType::Invalid;
      Vec2 m_pos{};
      bool m_isLeftPressed  = false;
      bool m_isRightPressed = false;
      bool m_isWheelPressed = false;
    }; // class MouseEvent

    CMouse() = default;
    Vec2 getPosVec() const noexcept;
    float getPosX() const noexcept;
    float getPosY() const noexcept;
    bool isInWindow() const noexcept;
    bool isLeftPressed() const noexcept;
    bool isRightPressed() const noexcept;
    bool isWheelPressed() const noexcept;
    int32 wheelDelta() const noexcept;
    bool isWheelRotated() const noexcept;
    [[nodiscard]] CMouseEvent read();
    bool isEmpty() const noexcept;
    void flush();
    size_t curBufferSize() const noexcept;
    size_t maxBufferSize() const noexcept;

    void onMouseMove(int32 x_in, int32 y_in);
    void onLeftIsPressed();
    void onLeftIsReleased();
    void onRightIsPressed();
    void onRightIsReleased();
    void onWheelIsPressed();
    void onWheelIsReleased();
    void onWheelUp();
    void onWheelDown();
    void onWheelAtRest();
    void onMouseLeave();
    void onMouseEnter();
    void onWheelDelta(int32 delta);
    void trimBuffer();

  private:
    FQueue<CMouseEvent> m_buffer{};
    static constexpr size_t m_bufferSize = 16;
    Vec2 m_pos{};
    static constexpr int32 m_wheelDelta = 120;
    int32 m_wheelDeltaCarry             = 0;
    bool m_isLeftPressed                = false;
    bool m_isRightPressed               = false;
    bool m_isWheelPressed               = false;
    bool m_isInWindow                   = false;
    bool m_isWheelRest                  = true;;
  };
}