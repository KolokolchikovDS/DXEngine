export module Engine.Runtime.Systems.Input;

import Engine.Runtime.Input;

import Engine.Foundation.ObjectId;

namespace sys
{
  export class CInputSystem
  {
  public:
    explicit CInputSystem(const input::CInputController& inputController)
      : m_inputController{inputController}
    {}

    

  private:
    const input::CInputController& m_inputController;
  };
}