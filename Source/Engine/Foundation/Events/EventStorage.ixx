export module Engine.Foundation.EventSystem:EventStorage;
import Engine.Foundation.CoreTypes;
import :Event;

namespace eventSystem
{
  struct SEventStorage
  {

    // Main WindowEvent
    CEvent<> OnPauseApp{};
    CEvent<> OnResumeApp{};
    CEvent<int32, int32> OnMainWindowResized{};

    
    // test events
    CEvent<int32, int32> testEventInts{};
    CEvent<double, double> testEventDoubles{};
    CEvent<float, float, float> testEventFloats{};
  };

  export SEventStorage g_eventStorage;
}