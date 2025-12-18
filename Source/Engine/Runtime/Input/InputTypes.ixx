export module Engine.Runtime.Input.Types;

import Engine.Foundation.CoreTypes;


export namespace input
{
  enum class EMouseInputType : uint8
  {
    Undefined,
    WheelRotate,
    LeftButtonClick,
    RightButtonClick,
    WheelButtonClick,
  };

  
  enum class EKeyboardInputType : uint8
  {
    Undefined,
    ButtonDown,
  };

  
  enum class EActionState : uint8
  {
    None,
    Triggered,
    Canceled,
    Complete,
  };

}