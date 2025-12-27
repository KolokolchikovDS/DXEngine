export module Engine.Runtime.GameObject.InputComponent;

import Engine.Runtime.Gameplay.Systems.Input;

import Engine.Runtime.Input.KeyboardAction;
import Engine.Runtime.Input.MouseAction;

import Engine.Foundation.CoreTypes;


namespace gameplay
{
  export class CInputComponent
  {
  public:
    explicit CInputComponent(gameplay::CInputSystem& inputSystem)
      : m_inputSystem{&inputSystem}
    {
    }

    void attachKeyboardAction(const FString& name, input::CKeyboardAction action)
    {
      m_inputSystem->attachKeyboardAction(name, std::move(action));
    }

    void attachMouseAction(const FString& name, input::CMouseAction action)
    {
      m_inputSystem->attachMouseAction(name, std::move(action));
    }

    input::CKeyboardAction* keyboardAction(const FString& name)
    {
      return m_inputSystem->keyboardAction(name);
    }

    const input::CKeyboardAction* keyboardAction(const FString& name) const
    {
      return m_inputSystem->keyboardAction(name);
    }

    input::CMouseAction* mouseAction(const FString& name)
    {
      return m_inputSystem->mouseAction(name);
    }

    const input::CMouseAction* mouseAction(const FString& name) const
    {
      return m_inputSystem->mouseAction(name);
    }

  private:
    gameplay::CInputSystem* m_inputSystem;
  };
}