module;
#include <string>
#include <type_traits>
#include <charconv>
#include <format>
#include <ostream>
#include <utility>
export module Engine.Foundation.StringUtils;
import Engine.Foundation.CoreTypes;


export namespace utils
{
  template <typename T>
    requires std::is_arithmetic_v<T>
  FString toString(
      T value,
      std::chars_format fmt = std::chars_format::general,
      int precision         = 8)
  {
    if constexpr (std::is_integral_v<T>)
    {
      FArray<char, 32> buf{};
      auto [ptr, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), value, 10);
      if (ec != std::errc{})
        return FString{};
      return FString{buf.data(), static_cast<size_t>(ptr - buf.data())};
    }
    else
    {
      FArray<char, 128> buf{};
      auto [ptr, ec] = std::to_chars(
          buf.data(),
          buf.data() + buf.size(),
          static_cast<long double>(value),
          fmt,
          precision
          );
      if (ec != std::errc{})
        return FString{};
      return FString{buf.data(), static_cast<size_t>(ptr - buf.data())};
    }
  }

  inline FWString asciiToWide(const char* data, size_t len)
  {
    FWString ws;
    ws.reserve(len);
    for (size_t idx = 0; idx < len; ++idx)
      ws.push_back(static_cast<wchar_t>(static_cast<unsigned char>(data[idx])));
    return ws;
  }

  template <typename T>
    requires std::is_arithmetic_v<T>
  FWString toWString(
      T value,
      std::chars_format fmt = std::chars_format::general,
      int precision         = 8)
  {
    if constexpr (std::is_integral_v<T>)
    {
      std::array<char, 32> buf{};
      auto [ptr, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), value, 10);
      if (ec != std::errc{})
        return FWString{};
      const size_t len = static_cast<size_t>(ptr - buf.data());
      return asciiToWide(buf.data(), len);
    }
    else
    {
      std::array<char, 128> buf{};
      auto [ptr, ec] = std::to_chars(
          buf.data(),
          buf.data() + buf.size(),
          static_cast<long double>(value),
          fmt,
          precision
          );
      if (ec != std::errc{})
        return FWString{};
      const size_t len = static_cast<size_t>(ptr - buf.data());
      return asciiToWide(buf.data(), len);
    }
  }

  template <typename T>
    requires std::is_arithmetic_v<T>
  void appendU32String(
      FU32String& out,
      T value,
      std::chars_format fmt = std::chars_format::general,
      int precision         = 6)
  {
    char buf[128];
    std::to_chars_result res;

    if constexpr (std::is_integral_v<T>)
    {
      res = std::to_chars(buf, buf + sizeof(buf), value);

      if (res.ec != std::errc{})
        return;

      const size_t fullLength = static_cast<size_t>(res.ptr - buf);

      const bool isNegative   = (buf[0] == '-');
      const size_t digitStart = isNegative ? 1 : 0;
      const size_t digitCount = fullLength - digitStart;

      if (digitCount > 4)
      {
        const size_t separators = (digitCount - 1) / 3;
        const size_t newLength  = fullLength + separators;

        const size_t baseIndex = out.size();
        out.append(newLength, U'\0');

        size_t readIdx   = fullLength;
        size_t writeIdx  = newLength;
        int groupCounter = 0;

        while (readIdx > digitStart)
        {
          --readIdx;
          --writeIdx;

          if (groupCounter == 3)
          {
            out[baseIndex + writeIdx] = U'\'';
            --writeIdx;
            groupCounter = 0;
          }

          out[baseIndex + writeIdx] = static_cast<char32_t>(buf[readIdx]);
          ++groupCounter;
        }

        if (isNegative)
          out[baseIndex] = U'-';

        return;
      }
    }
    else
      res = std::to_chars(buf, buf + sizeof(buf), value, fmt, precision);

    if (res.ec != std::errc{})
      return;

    const size_t length    = static_cast<size_t>(res.ptr - buf);
    const size_t baseIndex = out.size();
    out.append(length, U'\0');

    for (size_t idx = 0; idx < length; ++idx)
      out[baseIndex + idx] = static_cast<char32_t>(buf[idx]);
  }

  template <typename T>
    requires std::is_arithmetic_v<T>
  FU32String toU32String(
      T value,
      std::chars_format fmt = std::chars_format::general,
      int precision         = 6)
  {
    FU32String out;
    appendU32String(out, value, fmt, precision);
    return out;
  }

  template <typename... Args>
  void formatToStream(std::ostream& os, std::format_string<Args...> fmt, Args&&... args)
  {
    char buffer[256];
    auto result        = std::format_to_n(buffer, sizeof(buffer) - 1, fmt, std::forward<Args>(args)...);
    *result.out        = '\0';
    auto written_bytes = result.out - buffer;
    os.write(buffer, written_bytes);
  }

  template <typename... Args>
  FString formatToFstring(std::format_string<Args...> fmt, Args&&... args)
  {
    char buffer[256];
    auto result = std::format_to_n(buffer, sizeof(buffer) - 1, fmt, std::forward<Args>(args)...);
    *result.out = '\0';
    return FString(buffer);
  }
}