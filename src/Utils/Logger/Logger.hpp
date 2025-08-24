#pragma once
#include <Windows.h>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdio>
#include <memory_resource>
#include <mutex>
#include <string>

namespace log
{
  class Logger final
  {
    std::array<std::byte, 10240> m_rawBuffer{};
    std::pmr::monotonic_buffer_resource m_bufferResource;
    std::pmr::vector<std::pmr::string> m_strings;
    std::mutex m_mutex;

  public:
    static Logger& get()
    {
      static Logger instance;
      return instance;
    }

    template <typename... Types>
    void log(Types&&... args)
    {
      std::lock_guard lg{m_mutex};
      logging(std::forward<Types>(args)...);
    }

  private:
    Logger()
      : m_bufferResource{m_rawBuffer.data(), m_rawBuffer.size(), std::pmr::get_default_resource()},
        m_strings{&m_bufferResource}
    {
    }
    Logger(const Logger&)             = delete;
    Logger(const Logger&&)            = delete;
    Logger& operator=(const Logger&)  = delete;
    Logger& operator=(const Logger&&) = delete;

    template <typename T>
    void logging(T&& arg)
    {
      logs(std::forward<T>(arg));
      printLog();
      m_strings.clear();
    }

    template <typename T, typename... Types>
    void logging(T&& arg, Types&&... args)
    {
      logs(std::forward<T>(arg));
      logging(std::forward<Types>(args)...);
    }

    inline void printLog()
    {
      for (const auto& s : m_strings)
      {
        OutputDebugString(s.c_str());
      }
      OutputDebugString("\n");
    }


    inline void logs(const char* arg)
    {
      if (!arg)
      {
        m_strings.emplace_back(" Is nullptr");
        return;
      }
      m_strings.emplace_back(arg);
    }

    template <typename T>
      requires std::is_floating_point_v<T> || std::is_integral_v<T>
    void logs(T arg)
    {
      static constexpr size_t BufferSize = 64;
      char thread_local buffer[BufferSize];

      if constexpr (std::is_integral_v<T>)
      {
        snprintf(buffer, BufferSize, "%d", static_cast<int>(arg));
      }
      else if constexpr (std::is_floating_point_v<T>)
      {
        snprintf(buffer, BufferSize, "%.6f", static_cast<double>(arg));
      }

      m_strings.emplace_back(buffer);
    }

    template <typename T>
      requires std::is_pointer_v<T> && (!std::is_same_v<T, const char*>)
    void logs(T arg)
    {
      static constexpr size_t BufferSize = 64;
      char thread_local buffer[BufferSize];

      if (arg)
      {
        snprintf(buffer, BufferSize, " Address 0x%zx", reinterpret_cast<uintptr_t>(arg));
        m_strings.emplace_back(buffer);
      }
      else
      {
        m_strings.emplace_back(" is nullptr ");
      }
    }

    template <typename T>
      requires std::is_same_v<std::decay_t<T>, std::nullptr_t>
    void logs(T arg)
    {
      m_strings.emplace_back(" is nullptr ");
    }

    inline void logs(std::string&& arg) { m_strings.emplace_back(arg.c_str()); }

    inline void logs(std::string& arg) { m_strings.emplace_back(arg.c_str()); }

    inline void logs() { m_strings.emplace_back(" "); }

    template <>
    void logs<bool>(bool arg)
    {
      arg ? m_strings.emplace_back(" TRUE ") : m_strings.emplace_back(" FALSE ");
    }

    template <>
    void logs<const wchar_t*>(const wchar_t* arg)
    {
      static constexpr size_t BufferSize = 256;
      char thread_local buffer[BufferSize];

      if (!arg)
      {
        m_strings.emplace_back("Is nullptr");
      }

      int size = WideCharToMultiByte(CP_UTF8, 0, arg, -1, nullptr, 0, nullptr, nullptr);
      if (size == 0 || size > static_cast<int>(BufferSize))
      {
        m_strings.emplace_back(" Conversion error or too long ");
      }
      WideCharToMultiByte(CP_UTF8, 0, arg, -1, buffer, size, nullptr, nullptr);

      m_strings.emplace_back(buffer);
    }

    inline void logs(std::wstring& arg) { logs(arg.c_str()); }

    template <>
    void logs<wchar_t>(wchar_t arg)
    {
      logs(&arg);
    }

    template <>
    void logs<void*>(void* arg)
    {
      m_strings.emplace_back(" IS VOID PTR ");
    }

    template <typename Key, typename Value>
    void logs(const std::pair<const Key, Value>& arg)
    {
      logs(arg.first);
      logs(": ");
      logs(arg.second);
    }
  };

} // Logger namespace


#define LOG_WARNING(...) log::Logger::get().log("warning ", "FILE: ", __FILE__, " LINE: ", __LINE__, __VA_ARGS__)
#define LOG_ERROR(...) log::Logger::get().log("error ", "FILE: ", __FILE__, " LINE: ", __LINE__, __VA_ARGS__)
#define LOG_MESSAGE(...) log::Logger::get().log("information ", "FILE: ", __FILE__, " LINE: ", __LINE__, __VA_ARGS__)
