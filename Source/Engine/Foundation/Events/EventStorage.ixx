module;
export module Engine.Foundation.EventStorage;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Event;

namespace eventSystem
{
  export struct EventStorage
  {
    // Main WindowEvent
    CEvent<> OnPauseApp{"OnPauseApp"};
    CEvent<> OnResumeApp{"OnResumeApp"};
    CEvent<int32, int32> OnMainWindowResized{"OnMainWindowResized"};
  };

  export EventStorage g_eventStorage;
}