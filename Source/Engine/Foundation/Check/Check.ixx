export module Engine.Foundation.Check;
import Engine.Foundation.Logger;
import <cassert>;

namespace check
{
  export [[nodiscard]] inline bool ensure(bool condition, const char* logMsg)
  {
    if (condition)
      return true;
    logError(logMsg);
    assert(false);
    return false;
  }

}