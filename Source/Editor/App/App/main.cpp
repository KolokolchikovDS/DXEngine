#include <tbb/tbbmalloc_proxy.h>
import Editor.App;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;

int32 main(int32 argc, char** argv)
{

  logInfo("START CREATING APP");
  app::CApp app;
  logInfo("END CREATING APP");
  
  if (const auto ecode = app.go(); ecode.has_value())
    return ecode.value();

  return -1;
}