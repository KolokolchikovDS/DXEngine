import Engine.App;

import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;


int32 main()
{
  logInfo("START CREATING APP");
  FUniquePtr<app::CApplication> pApp = makeUniquePtr<app::CApplication>();
  logInfo("END CREATING APP");
  
  if (const auto ecode = pApp->go(); ecode.has_value())
    return ecode.value();

  return -1;
}