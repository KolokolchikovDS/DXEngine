export module Engine.Runtime.Input.Action;

import Engine.Runtime.Input.Controller;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

#include "Boost/libs/core/include/boost/core/default_allocator.hpp"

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
        m_keyCode{keyCode},
        m_isActive{true}
    {
      if (m_inputType == EInputType::KeyboardButton)
        if (keyCode == '')
        {
          m_isActive = false;
          logError("Action ", m_name, " = No key code is assigned to the action with the keyboard input type.");
        }
    }

    void update(float dt, const CInputController& controller)
    {
      if (!m_isActive)
        return;
      
      switch (m_inputType)
      {
      case EInputType::MouseLeftButton:
      {
        
      }
      case EInputType::MouseRightButton:
      {
        
      }
      case EInputType::MouseWheelButton:
      {
        
      }
      case EInputType::MouseWheelRotate:
      {
        
      }
      case EInputType::KeyboardButton:
      {
        
      }
      case EInputType::Undefined:
      default:        
      }
    }


    std::string_view name() const noexcept { return std::string_view{m_name}; }
    float threshold() const noexcept { return m_threshold; }
    void setThreshold(float threshold) noexcept { m_threshold = threshold; }
    EInputType type() const noexcept { return m_inputType; }
    void activation() noexcept { m_isActive = true; }
    void deActivation() noexcept { m_isActive = false; }

    EActionState state() const noexcept { return m_state; }

  private:
    FString m_name;
    float m_threshold      = 0.0f;
    EInputType m_inputType = EInputType::Undefined;
    const char m_keyCode;
    EActionState m_state   = EActionState::Invalid;
    bool m_isActive        = false;
  };
}