export module Engine.Runtime.Input.KeyboardAction;

import Engine.Runtime.Input.Controller;
import Engine.Runtime.Input.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

import <string>;


namespace input
{
  export class CKeyboardAction
  {
  public:
    explicit CKeyboardAction(std::string_view name, EKeyboardInputType type, const char keyCode)
      : m_name{name},
        m_inputType{type},
        m_keyCode{keyCode}
    {
      if (keyCode == '')
        logError("Action ", m_name, " = No key code is assigned to the action with the keyboard input type.");
    }

    void update(float dt, const CInputController& controller) noexcept
    {
      switch (m_inputType)
      {
      case EKeyboardInputType::Undefined:
        break;
      case EKeyboardInputType::KeyboardButtonDown:
      {
        if (controller.isKeyPressed(m_keyCode))
          m_state = EActionState::Triggered;
        else
        {
          if (m_state == EActionState::Triggered)
            m_state = EActionState::Complete;
          else
            m_state = EActionState::None;
        }
        break;
      }
      default:
      
      }
    }


    std::string_view name() const noexcept { return std::string_view{m_name}; }

    EKeyboardInputType type() const noexcept { return m_inputType; }

    void activation(EKeyboardInputType type) noexcept { m_inputType = type; }
    void deactivation() noexcept { m_inputType = EKeyboardInputType::Undefined; }

    EActionState state() const noexcept { return m_state; }

  private:
    FString m_name;
    EKeyboardInputType m_inputType = EKeyboardInputType::Undefined;
    const char m_keyCode;
    EActionState m_state = EActionState::None;
  };
}