export module Engine.Runtime.GameObject.InputComponent;

import Engine.Runtime.Systems.Input;


namespace object
{
  export class CInputComponent
  {
  public:
    explicit CInputComponent(sys::CInputSystem& inputSystem)
      : m_inputSystem{inputSystem}
    {
    }

  private:
    sys::CInputSystem& m_inputSystem;
  };
}