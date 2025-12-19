export module Engine.Runtime.Input.MouseAction;

import Engine.Runtime.Input.Controller;
import Engine.Runtime.Input.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

import <string>;


namespace input
{
  export class CMouseAction
  {
  public:
    explicit CMouseAction(std::string_view name, EMouseInputType type)
      : m_name{name},
        m_inputType{type}
    {
    }

    void update(const CInputController& controller) noexcept
    {
      switch (m_inputType)
      {
      case EMouseInputType::Undefined:
        break;
      case EMouseInputType::LeftButtonClick:
      {
        updateMousePosition(controller);
        if (controller.mouseLeftButtonPressed())
        {
          if (m_state == EActionState::None)
            m_state = EActionState::Triggered;
        }
        else
        {
          if (m_state == EActionState::Triggered)
            m_state = EActionState::Complete;
          else
            m_state = EActionState::None;
        }
        break;
      }
      case EMouseInputType::RightButtonClick:
      {
        updateMousePosition(controller);
        if (controller.mouseRightButtonPressed())
        {
          if (m_state == EActionState::None)
            m_state = EActionState::Triggered;
        }
        else
        {
          if (m_state == EActionState::Triggered)
            m_state = EActionState::Complete;
          else
            m_state = EActionState::None;
        }
        break;
      }
      case EMouseInputType::WheelButtonClick:
      {
        updateMousePosition(controller);
        if (controller.mouseWheelPressed())
        {
          if (m_state == EActionState::None)
            m_state = EActionState::Triggered;
        }
        else
        {
          if (m_state == EActionState::Triggered)
            m_state = EActionState::Complete;
          else
            m_state = EActionState::None;
        }
        break;
      }
      case EMouseInputType::WheelRotate:
      {
        updateMousePosition(controller);
        if (controller.mouseWheelRotated())
        {
          if (m_state == EActionState::None)
            m_state = EActionState::Triggered;

          m_mouseWheelDelta = controller.mouseWheelDelta();
        }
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
        logError("CMouseAction ", m_name, "  not implemented input type.");
      }
    }

    int32 mouseWheelDelta() const noexcept { return m_mouseWheelDelta; }
    Vec2 mousePosition() const noexcept { return m_mousePos; }

    Vec2 mouseMovementVec() const noexcept { return  m_mousePos - m_prevMousePos;}
    Vec2 mouseMovementDirection() const noexcept { return mouseMovementVec().normalize(); }
    float mouseMovementDistance() const noexcept{ return m_mousePos.distance(m_prevMousePos); }

    std::string_view name() const noexcept { return std::string_view{m_name}; }

    EMouseInputType type() const noexcept { return m_inputType; }

    void activation(EMouseInputType type) noexcept { m_inputType = type; }
    void deactivation() noexcept { m_inputType = EMouseInputType::Undefined; }

    EActionState state() const noexcept { return m_state; }

  private:
    void updateMousePosition(const CInputController& controller) noexcept
    {
      m_prevMousePos = m_mousePos;
      m_mousePos     = controller.mousePosition();
    }


    FString m_name;
    Vec2 m_prevMousePos;
    Vec2 m_mousePos;
    int32 m_mouseWheelDelta     = 0;
    EMouseInputType m_inputType = EMouseInputType::Undefined;
    EActionState m_state        = EActionState::None;
  };
}