export module Engine.Runtime.Gameplay.Systems.Input;

import Engine.Runtime.Input.Controller;
import Engine.Runtime.Input.KeyboardAction;
import Engine.Runtime.Input.MouseAction;

import Engine.Foundation.ObjectId;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;


namespace gameplay
{
  export class CInputSystem
  {
  public:
    explicit CInputSystem(const input::CInputController& inputController)
      : m_inputController{inputController}
    {
    }

    void attachKeyboardAction(const FString& name, input::CKeyboardAction action)
    {
      auto [_, res] = m_keyboardActions.try_emplace(name, std::move(action));
      if (!res)
        logError("CInputSystem:attachKeyboardAction try emplace action ", name, " failed.");
    }

    void detachKeyboardAction(const FString& name)
    {
      if (auto it = m_keyboardActions.find(name); it != m_keyboardActions.end())
        m_keyboardActions.erase(it);
    }

    void attachMouseAction(const FString& name, input::CMouseAction action)
    {
      auto [_, res] = m_mouseActions.try_emplace(name, std::move(action));
      if (!res)
        logError("CInputSystem:attachMouseAction try emplace action ", name, " failed.");
    }

    void detachMouseAction(const FString& name)
    {
      if (auto it = m_mouseActions.find(name); it != m_mouseActions.end())
        m_mouseActions.erase(it);
    }

    void updateInput()
    {
      for (auto& [name, action] : m_keyboardActions)
        action.update(m_inputController);

      for (auto& [name, action] : m_mouseActions)
        action.update(m_inputController);
    }

    input::CKeyboardAction* keyboardAction(const FString& name)
    {
      if (auto it = m_keyboardActions.find(name); it != m_keyboardActions.end())
        return &it->second;
      logError("Keyboard Action ", name, " not found");
      return nullptr;
    }

    const input::CKeyboardAction* keyboardAction(const FString& name) const
    {
      if (auto it = m_keyboardActions.find(name); it != m_keyboardActions.end())
        return &it->second;
      logError("Keyboard Action ", name, " not found");
      return nullptr;
    }
    
    input::CMouseAction* mouseAction(const FString& name)
    {
      if (auto it = m_mouseActions.find(name); it != m_mouseActions.end())
        return &it->second;
      logError("Mouse Action ", name, " not found");
      return nullptr;
    }

    const input::CMouseAction* mouseAction(const FString& name) const
    {
      if (auto it = m_mouseActions.find(name); it != m_mouseActions.end())
        return &it->second;
      logError("Mouse Action ", name, " not found");
      return nullptr;
    }

  private:
    FHashFlatMap<FString, input::CKeyboardAction> m_keyboardActions;
    FHashFlatMap<FString, input::CMouseAction> m_mouseActions;

    const input::CInputController& m_inputController;
  };
}