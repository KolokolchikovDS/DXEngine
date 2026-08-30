module;
module Engine.Runtime.Input.MouseAction;

import Engine.Runtime.Input.Controller;
import Engine.Runtime.Input.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

namespace input
{
  CMouseAction::CMouseAction(FString name, EMouseInputType type)
    : m_name{name},
      m_inputType{type}
  {
  }

  void CMouseAction::update(const CInputController& controller) noexcept
  {
    updateMousePosition(controller);

    switch (m_inputType)
    {
    case EMouseInputType::Undefined:
      break;
    case EMouseInputType::LeftButtonClick:
      updateButtonState(controller.mouseLeftButtonPressed());
      break;
    case EMouseInputType::RightButtonClick:
      updateButtonState(controller.mouseRightButtonPressed());
      break;
    case EMouseInputType::WheelButtonClick:
      updateButtonState(controller.mouseWheelPressed());
      break;
    case EMouseInputType::WheelRotate:
      updateButtonState(controller.mouseWheelRotated());
      m_mouseWheelDelta = controller.mouseWheelDelta();
      break;
    default:
      logError("CMouseAction ", m_name, "  not implemented input type.");
    }
  }

  void CMouseAction::updateButtonState(bool buttonPressed) noexcept
  {
    if (buttonPressed)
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
  }

  void CMouseAction::updateMousePosition(const CInputController& controller) noexcept
  {
    m_prevMousePos = m_mousePos;
    m_mousePos     = controller.mousePosition();
  }
}