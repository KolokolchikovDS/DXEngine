#include <iostream>
#include <tbb/tbb.h>

import MApp;


int main(int argc, char** argv)
{
  tbb::parallel_invoke([]() { std::cout << "TBB "; }, []() { std::cout << "TBB "; }, []() { std::cout << "TBB "; });

  app::CApp app;
  
  if (const auto ecode = app.go(); ecode.has_value())
    return ecode.value();

  return -1;
}