export module Engine.Runtime.Input;

import Engine.Platform.Window.Keyboard;
import Engine.Platform.Window.Mouse;

namespace input
{
  export class CInputSystem
  {
  public:
    CInputSystem(const wnd::CMouse& mouse, const wnd::CKeyboard& kbd)
      : m_mouse{mouse},
        m_keyboard{kbd}
    {
    }

  private:
    const wnd::CMouse& m_mouse;
    const wnd::CKeyboard& m_keyboard;
  };
}