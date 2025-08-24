#include "App/App/App.hpp"


int main(int argc, char** argv)
{
  app::App application;

  if (const auto ecode = application.go(); ecode.has_value())
    return ecode.value();

  return -1;
}