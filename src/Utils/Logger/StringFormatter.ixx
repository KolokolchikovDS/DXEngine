module;
#include <Windows.h>
#include <cstddef>
#include <cstdio>

export module StringFormatter;
import <array>;
import <memory_resource>;
import <memory>;

namespace logger
{
  export class CStringFormatter
  {
  public:
    CStringFormatter() = default;
    ~CStringFormatter() { m_string.clear(); }

    template <typename... Types>
    void createLogString(Types&&... args)
    {
      logging(std::forward<Types>(args)...);
    }

    const char* getLogStr() const { return m_string.c_str(); }

  private:
    template <typename T>
    void logging(T&& arg)
    {
      logs(std::forward<T>(arg));
    }

    template <typename T, typename... Types>
    void logging(T&& arg, Types&&... args)
    {
      logs(std::forward<T>(arg));
      logging(std::forward<Types>(args)...);
    }

    inline void logs(const char* arg)
    {
      if (!arg)
      {
        m_string += " Is nullptr";
        return;
      }
      m_string += arg;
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

      m_string += buffer;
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
        m_string += buffer;
      }
      else
      {
        m_string += " is nullptr ";
      }
    }

    template <typename T>
      requires std::is_same_v<std::decay_t<T>, std::nullptr_t>
    void logs(T arg)
    {
      m_string += " is nullptr ";
    }


    inline void logs(std::string&& arg) { m_string += arg; }

    inline void logs(std::string& arg) { m_string += arg; }

    inline void logs() { m_string += " "; }

    template <>
    void logs<bool>(bool arg)
    {
      arg ? m_string += " TRUE " : m_string += " FALSE ";
    }

    template <>
    void logs<const wchar_t*>(const wchar_t* arg)
    {
      static constexpr size_t BufferSize = 256;
      char thread_local buffer[BufferSize];

      if (!arg)
      {
        m_string += "Is nullptr";
        return;
      }

      int size = WideCharToMultiByte(CP_UTF8, 0, arg, -1, nullptr, 0, nullptr, nullptr);
      if (size == 0 || size > static_cast<int>(BufferSize))
      {
        m_string += " Conversion error or too long ";
      }
      WideCharToMultiByte(CP_UTF8, 0, arg, -1, buffer, size, nullptr, nullptr);

      m_string += buffer;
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
      m_string += " IS VOID PTR ";
    }

    template <typename Key, typename Value>
    void logs(const std::pair<Key, Value>& arg)
    {
      logs("Key: ");
      logs(arg.first);
      logs(", Value: ");
      logs(arg.second);
    }

  private:
    thread_local static inline std::array<std::byte, 10240> m_rawBuffer{};
    thread_local static inline std::pmr::monotonic_buffer_resource m_bufferResource{
        m_rawBuffer.data(),
        m_rawBuffer.size(),
        std::pmr::get_default_resource()};
    thread_local static inline std::pmr::string m_string{&m_bufferResource};
  };
}