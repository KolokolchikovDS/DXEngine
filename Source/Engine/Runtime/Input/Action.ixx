export module Engine.Runtime.Input.Action;

import Engine.Runtime.Input.Controller;

import Engine.Foundation.CoreTypes;

import <string>;

namespace input
{
  export enum class EInputType : uint8
  {
    Undefined,
    MouseLeftButton,
    MouseRightButton,
    MouseWheelButton,
    MouseWheelRotate,
    KeyboardButton,
  };

  export enum class EActionState : uint8
  {
    Invalid,
    Triggered,
    Canceled,
    Complete,
  };


  export class CAction
  {
  public:
    explicit CAction(std::string_view name, EInputType type, const char keyCode = '', float threshold = 0.0f)
      : m_name{name},
        m_threshold{threshold},
        m_inputType{type},
        m_keyCode{keyCode}
    {}

    void update(float dt, const CInputController& controller)
    {
      
    }

  private:
    FString m_name;
    float m_threshold      = 0.0f;
    EInputType m_inputType = EInputType::Undefined;
    const char m_keyCode   = '';
    EActionState m_state   = EActionState::Invalid;
  };
}