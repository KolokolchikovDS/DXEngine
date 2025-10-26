#pragma once
#include <stdexcept>
#include <string>
#include <source_location>


class CEngineException : public std::runtime_error
{
public:
  explicit CEngineException(
      std::string_view msg,
      std::source_location loc = std::source_location::current())
    : std::runtime_error(format(msg, loc))
  {
  }

private:
  static std::string format(
      std::string_view msg,
      const std::source_location& loc)
  {
    std::string s;
    s += msg;
    s += "\nFile: ";
    s += loc.file_name();
    s += "\nFunction: ";
    s += loc.function_name();
    s += "\nLine: ";
    s += std::to_string(loc.line());
    return s;
  }
};