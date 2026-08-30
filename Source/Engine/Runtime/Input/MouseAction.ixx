export module Engine.Runtime.Input.MouseAction;

import Engine.Runtime.Input.Controller;
import Engine.Runtime.Input.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;


namespace input
{
  export class CMouseAction
  {
  public:
    explicit CMouseAction(FString name, EMouseInputType type);

    void update(const CInputController& controller) noexcept;

    int32 mouseWheelDelta() const noexcept { return m_mouseWheelDelta; }
    Vec2 mousePosition() const noexcept { return m_mousePos; }

    Vec2 mouseDelta() const noexcept { return m_mousePos - m_prevMousePos; }
    Vec2 mouseMovementDirection() const noexcept { return mouseDelta().normalize(); }
    float mouseMovementDistance() const noexcept { return m_mousePos.distance(m_prevMousePos); }

    FString name() const noexcept { return FString{m_name}; }

    EMouseInputType type() const noexcept { return m_inputType; }

    void activation(EMouseInputType type) noexcept { m_inputType = type; }
    void deactivation() noexcept { m_inputType = EMouseInputType::Undefined; }

    EActionState state() const noexcept { return m_state; }

  private:
    void updateButtonState(bool buttonPressed) noexcept;
    void updateMousePosition(const CInputController& controller) noexcept;

    FString m_name;
    Vec2 m_prevMousePos;
    Vec2 m_mousePos;
    int32 m_mouseWheelDelta     = 0;
    EMouseInputType m_inputType = EMouseInputType::Undefined;
    EActionState m_state        = EActionState::None;
  };
}