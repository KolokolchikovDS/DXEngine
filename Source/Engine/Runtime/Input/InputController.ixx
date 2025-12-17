export module Engine.Runtime.Input.Controller;

import Engine.Platform.Window.Keyboard;
import Engine.Platform.Window.Mouse;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;

namespace input
{
  export class CInputController
  {
  public:
    CInputController(const wnd::CMouse& mouse, const wnd::CKeyboard& kbd)
      : m_mouse{mouse},
        m_keyboard{kbd}
    {
    }

    // Mouse
    Vec2 mousePosition() const noexcept { return m_mouse.getPosVec(); }
    bool mouseLeftButtonPressed() const noexcept { return m_mouse.isLeftPressed(); }
    bool mouseRightButtonPressed() const noexcept { return m_mouse.isRightPressed(); }
    bool mouseWheelPressed() const noexcept { return m_mouse.isWheelPressed(); }
    bool mouseWheelRotated() const noexcept { return m_mouse.isWheelRotated(); }
    int32 mouseWheelDelta() const noexcept { return m_mouse.wheelDelta(); }
    
    // Keyboard
    bool isKeyPressed(unsigned char keycode) const noexcept { return m_keyboard.isKeyPressed(keycode); }

  private:
    const wnd::CMouse& m_mouse;
    const wnd::CKeyboard& m_keyboard;
  };
}