module;
#include <Windows.h>
#include <cstddef>
#include <cstdio>

export module Engine.Foundation.Logger:StringFormatter;
import Engine.Foundation.CoreTypes;
import <array>;
import <memory_resource>;
import <memory>;

namespace logger
{
  export class CStringFormatter
  {
  public:
    CStringFormatter()  = default;
    ~CStringFormatter() = default;

    template <typename... Ts>
    constexpr void createLog(Ts&&... args)
    {
      m_string.clear();
      logging(std::forward<Ts>(args)...);
    }

    constexpr const char* getLog() { return m_string.c_str(); }

  private:
    template <typename T>
    constexpr void logging(T&& arg)
    {
      logs(std::forward<T>(arg));
    }

    template <typename T, typename... Ts>
    constexpr void logging(T&& arg, Ts&&... args)
    {
      logs(std::forward<T>(arg));
      logging(std::forward<Ts>(args)...);
    }

    constexpr void logs(const char* arg)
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
    constexpr void logs(T arg)
    {
      static constexpr size_t BufferSize = 64;
      char thread_local buffer[BufferSize];

      if constexpr (std::is_integral_v<T>)
        snprintf(buffer, BufferSize, "%d", static_cast<int32>(arg));
      else if constexpr (std::is_floating_point_v<T>)
        snprintf(buffer, BufferSize, "%.6f", static_cast<double>(arg));

      m_string += buffer;
    }

    template <typename T>
      requires std::is_pointer_v<T> && (!std::is_same_v<T, const char*>)
    constexpr void logs(T arg)
    {
      static constexpr size_t BufferSize = 64;
      char thread_local buffer[BufferSize];

      if (arg)
      {
        snprintf(buffer, BufferSize, " Address 0x%zx", reinterpret_cast<uintptr_t>(arg));
        m_string += buffer;
      }
      else
        m_string += " is nullptr ";
    }

    template <typename T>
      requires std::is_same_v<std::decay_t<T>, std::nullptr_t>
    constexpr void logs(T arg)
    {
      m_string += " is nullptr ";
    }

    constexpr void logs(std::string_view arg) { m_string += arg.data(); }

    constexpr void logs(String&& arg) { m_string += arg; }

    constexpr void logs(String& arg) { m_string += arg; }

    constexpr void logs() { m_string += " "; }

    template <>
    constexpr void logs<bool>(bool arg)
    {
      arg ? m_string += " TRUE " : m_string += " FALSE ";
    }

    template <>
    constexpr void logs<const wchar_t*>(const wchar_t* arg)
    {
      static constexpr size_t BufferSize = 256;
      char thread_local buffer[BufferSize];

      if (!arg)
      {
        m_string += "Is nullptr";
        return;
      }

      int32 size = WideCharToMultiByte(CP_UTF8, 0, arg, -1, nullptr, 0, nullptr, nullptr);
      if (size == 0 || size > static_cast<int32>(BufferSize))
        m_string += " Conversion error or too long ";

      WideCharToMultiByte(CP_UTF8, 0, arg, -1, buffer, size, nullptr, nullptr);

      m_string += buffer;
    }

    inline void logs(WString& arg) { logs(arg.c_str()); }

    template <>
    constexpr void logs<wchar_t>(wchar_t arg)
    {
      logs(&arg);
    }

    template <>
    constexpr void logs<void*>(void* arg)
    {
      m_string += " IS VOID PTR ";
    }

    template <typename TKey, typename TValue>
    constexpr void logs(const std::pair<TKey, TValue>& arg)
    {
      logs("Key: ");
      logs(arg.first);
      logs(", Value: ");
      logs(arg.second);
    }

  private:
    thread_local static inline Array<std::byte, 10240> m_rawBuffer{};
    thread_local static inline std::pmr::monotonic_buffer_resource m_bufferResource{
        m_rawBuffer.data(),
        m_rawBuffer.size(),
        std::pmr::get_default_resource()};
    thread_local static inline std::pmr::string m_string{&m_bufferResource};
  };
}