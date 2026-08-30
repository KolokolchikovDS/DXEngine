module;
export module Engine.Foundation.EventSystem:EventStorage;
import Engine.Foundation.CoreTypes;
import :Event;

namespace eventSystem
{
  struct SEventStorage
  {
    // Main WindowEvent
    CEvent<> OnPauseApp{"OnPauseApp"};
    CEvent<> OnResumeApp{"OnResumeApp"};
    CEvent<int32, int32> OnMainWindowResized{"OnMainWindowResized"};

    // test events
    CEvent<int32, int32> testEventInts{"testEventInts"};
    CEvent<double, double> testEventDoubles{"testEventDoubles"};
    CEvent<float, float, float> testEventFloats{"testEventFloats"};
  };

  export SEventStorage g_eventStorage;
}