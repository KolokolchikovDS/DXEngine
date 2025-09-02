#include <tbb/tbbmalloc_proxy.h>
import Editor.App;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

int main(int argc, char** argv)
{

  logInfo("START CREATING APP");
  app::CApp app;
  logInfo("END CREATING APP");
  
  if (const auto ecode = app.go(); ecode.has_value())
    return ecode.value();

  return -1;
}