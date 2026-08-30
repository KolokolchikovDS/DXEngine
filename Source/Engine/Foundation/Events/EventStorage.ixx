module;
export module Engine.Foundation.EventSystem:EventStorage;
import Engine.Foundation.CoreTypes;
import :Event;

namespace eventSystem
{
  struct EventStorage
  {
    // Main WindowEvent
    CEvent<> OnPauseApp{"OnPauseApp"};
    CEvent<> OnResumeApp{"OnResumeApp"};
    CEvent<int32, int32> OnMainWindowResized{"OnMainWindowResized"};
  };

  export EventStorage g_eventStorage;
}