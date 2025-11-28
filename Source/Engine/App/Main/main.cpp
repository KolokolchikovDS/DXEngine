import Engine.App;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;


int32 main()
{
  logInfo("START CREATING APP");
  app::CApp app;
  logInfo("END CREATING APP");
  
  if (const auto ecode = app.go(); ecode.has_value())
    return ecode.value();

  return -1;
}