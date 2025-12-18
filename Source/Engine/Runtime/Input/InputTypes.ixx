export module Engine.Runtime.Input.Types;

import Engine.Foundation.CoreTypes;


export namespace input
{
  enum class EMouseInputType : uint8
  {
    Undefined,
    MouseMove,
    MouseWheelRotate,
    MouseLeftButtonClick,
    MouseRightButtonClick,
    MouseWheelButtonClick,
    MouseLeftButtonDoubleClick,
    MouseRightButtonDoubleClick,
  };

  
  enum class EKeyboardInputType : uint8
  {
    Undefined,
    KeyboardButtonDown,
  };

  
  enum class EActionState : uint8
  {
    None,
    Triggered,
    Canceled,
    Complete,
  };

}