export module Engine.Foundation.EventSystem:EventStorage;
import :Event;

namespace eventSystem
{
  struct SEventStorage
  {
    // test events
    CEvent<int, int> testEventInts{};
    CEvent<double, double> testEventDoubles{};
    CEvent<float, float, float> testEventFloats{};
  };

  export SEventStorage g_eventStorage;
}