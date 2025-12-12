export module Engine.Runtime.Input;

import Engine.Platform.Window.Keyboard;
import Engine.Platform.Window.Mouse;

namespace input
{
  export class CInputController
  {
  public:
    CInputController(const wnd::CMouse& mouse, const wnd::CKeyboard& kbd)
      : m_mouse{mouse},
        m_keyboard{kbd}
    { }

    void updateInput() {}

  private:
    const wnd::CMouse& m_mouse;
    const wnd::CKeyboard& m_keyboard;
  };
}