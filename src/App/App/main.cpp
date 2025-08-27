import App;

#include <iostream>
#include <tbb/tbb.h>


int main(int argc, char** argv)
{
  tbb::parallel_invoke([]() { std::cout << "TBB "; }, []() { std::cout << "TBB "; }, []() { std::cout << "TBB "; });

  app::App application;
  
  if (const auto ecode = application.go(); ecode.has_value())
    return ecode.value();

  return -1;
}