module;
#include <nvrhi/nvrhi.h>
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

    // Reallocate Buffers Event
    CEvent<nvrhi::BufferHandle> OnVertexBufferReallocated{"OnVertexBufferReallocated"};
    CEvent<nvrhi::BufferHandle> OnIndexBufferReallocated{"OnVertexBufferReallocated"};
    
    // test events
    CEvent<int32, int32> testEventInts{"testEventInts"};
    CEvent<double, double> testEventDoubles{"testEventDoubles"};
    CEvent<float, float, float> testEventFloats{"testEventFloats"};
  };

  export SEventStorage g_eventStorage;
}