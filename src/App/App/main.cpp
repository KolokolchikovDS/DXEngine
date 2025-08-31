#include <tbb/tbbmalloc_proxy.h>
#include <tbb/tbb.h>
#include <iostream>
import MApp;
import MLogger;
import MMath;

int main(int argc, char** argv)
{
  tbb::parallel_invoke([]() { std::cout << "TBB "; }, []() { std::cout << "TBB "; }, []() { std::cout << "TBB "; });

  logInfo("START CREATING APP");
  app::CApp app;
  logInfo("END CREATING APP");

  
  
  if (const auto ecode = app.go(); ecode.has_value())
    return ecode.value();

  return -1;
}