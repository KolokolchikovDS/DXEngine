module;
#include <Windows.h>
#include <array>
#include <memory_resource>
#include <memory>
#include <string>
#include <charconv>
#include <type_traits>
#include <utility>
#include <cstddef>
export module Engine.Foundation.StringFormatter;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;


namespace logger
{
  export class CStringFormatter
  {
  public:
    CStringFormatter() = default;
    ~CStringFormatter() = default;

    template <typename... Ts>
    void createLog(Ts&&... args)
    {
      clear();
      (logs(std::forward<Ts>(args)), ...);
    }

    const char* getLog() const
    {
      return m_string.c_str();
    }

  private:
    void clear()
    {
      m_bufferResource.release();
      m_string.clear();
    }

    void logs() { m_string += ' '; }

    void logs(bool value)
    {
      m_string += value ? "true" : "false";
    }

    void logs(const char* arg)
    {
      if (!arg)
      {
        m_string += "null";
        return;
      }
      m_string += arg;
    }

    void logs(char* arg)
    {
      logs(static_cast<const char*>(arg));
    }

    void logs(std::string_view sv)
    {
      m_string.append(sv.data(), sv.size());
    }

    void logs(const std::string& s)
    {
      logs(std::string_view{s});
    }

    void logs(std::string&& s)
    {
      logs(std::string_view{s});
    }

    void logs(const FString& s)
    {
      m_string.append(s.data(), s.size());
    }

    void logs(FString&& s)
    {
      m_string.append(s.data(), s.size());
    }

    void logs(const wchar_t* ws)
    {
      if (!ws)
      {
        m_string += "null";
        return;
      }
      int need = ::WideCharToMultiByte(CP_UTF8, 0, ws, -1, nullptr, 0, nullptr, nullptr);
      if (need <= 1) { return; }
      if (need <= static_cast<int>(c_smallWideBuf))
      {
        char buf[c_smallWideBuf];
        int written = ::WideCharToMultiByte(CP_UTF8, 0, ws, -1, buf, need, nullptr, nullptr);
        if (written > 1)
          m_string.append(buf, static_cast<size_t>(written - 1));
        return;
      }
      std::unique_ptr<char[]> tmp(new char[static_cast<size_t>(need)]);
      int written = ::WideCharToMultiByte(CP_UTF8, 0, ws, -1, tmp.get(), need, nullptr, nullptr);
      if (written > 1)
        m_string.append(tmp.get(), static_cast<size_t>(written - 1));
    }

    void logs(wchar_t* ws)
    {
      logs(static_cast<const wchar_t*>(ws));
    }

    void logs(const std::wstring& ws)
    {
      logs(ws.c_str());
    }

    void logs(const FWString& ws)
    {
      logs(ws.c_str());
    }

    void logs(wchar_t wc)
    {
      wchar_t one[2] = {wc, L'\0'};
      logs(one);
    }

    template <typename T>
      requires (std::is_integral_v<std::remove_reference_t<T>> && !std::is_same_v<std::remove_reference_t<T>, bool>)
    void logs(T v)
    {
      m_string += utils::toString(v);
    }

    template <typename T>
      requires std::is_floating_point_v<std::remove_reference_t<T>>
    void logs(T v)
    {
      m_string += utils::toString(v);
    }

    template <typename T>
      requires (std::is_pointer_v<std::remove_reference_t<T>> &&
                !std::is_same_v<std::remove_reference_t<T>, const char*> &&
                !std::is_same_v<std::remove_reference_t<T>, char*> &&
                !std::is_same_v<std::remove_reference_t<T>, const wchar_t*> &&
                !std::is_same_v<std::remove_reference_t<T>, wchar_t*>)
    void logs(T pointer)
    {
      if (!pointer)
      {
        m_string += "null";
        return;
      }
      FArray<char, 2 + 16> buf{};
      m_string += "0x";
      auto address    = static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(pointer));
      auto [end, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), address, 16);
      if (ec == std::errc{})
        m_string.append(buf.data(), static_cast<size_t>(end - buf.data()));
      else
        m_string += "??";
    }

    void logs(std::nullptr_t)
    {
      m_string += "null";
    }

    template <typename K, typename V>
    void logs(const std::pair<K, V>& pr)
    {
      logs("Key: ");
      logs(pr.first);
      logs(", Value: ");
      logs(pr.second);
    }

  private:
    static constexpr size_t c_smallWideBuf = 256;
    static thread_local inline FArray<std::byte, 10'240> m_rawBuffer{};
    static thread_local inline std::pmr::monotonic_buffer_resource m_bufferResource{m_rawBuffer.data(), m_rawBuffer.size(), std::pmr::get_default_resource()};
    static thread_local inline std::pmr::string m_string{&m_bufferResource};
  };
}