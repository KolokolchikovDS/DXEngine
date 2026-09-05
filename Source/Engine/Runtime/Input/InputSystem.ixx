module;
#include <utility>
#include <oneapi/tbb/scalable_allocator.h>
export module Engine.Runtime.Input.System;

import Engine.Runtime.Input.Controller;
import Engine.Runtime.Input.KeyboardAction;
import Engine.Runtime.Input.MouseAction;

import Engine.Platform.Window.Keyboard;
import Engine.Platform.Window.Mouse;

import Engine.Foundation.IdsExport;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.CpuProfiler;

namespace input
{
  export class CInputSystem
  {
  public:
    explicit CInputSystem(const wnd::CMouse& mouse, const wnd::CKeyboard& kbd)
      : m_inputController{mouse, kbd}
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

    void update()
    {
      core::ProfileCpu pf(__FUNCTION__, c_inputColor);
      
      for (auto& [name, action] : m_keyboardActions)
        action.update(m_inputController);

      for (auto& [name, action] : m_mouseActions)
        action.update(m_inputController);
    }
    
    const CKeyboardAction* keyboardAction(const FString& name) const
    {
      if (auto it = m_keyboardActions.find(name); it != m_keyboardActions.end())
        return &it->second;
      logError("Keyboard Action ", name, " not found");
      return nullptr;
    }
    
    const CMouseAction* mouseAction(const FString& name) const
    {
      if (auto it = m_mouseActions.find(name); it != m_mouseActions.end())
        return &it->second;
      logError("Mouse Action ", name, " not found");
      return nullptr;
    }

  private:
    FHashFlatMap<FString, CKeyboardAction> m_keyboardActions;
    FHashFlatMap<FString, CMouseAction> m_mouseActions;

    CInputController m_inputController;
  };
}