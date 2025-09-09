export module Engine.Foundation.StringUtils;
import Engine.Foundation.CoreTypes;
import <string>;
import <type_traits>;
import <concepts>;
import <charconv>;
import <cmath>;

export namespace utils
{
  template <typename T>
    requires std::is_arithmetic_v<T>
  String toString(
      T value,
      std::chars_format fmt = std::chars_format::general,
      int precision         = 8
      )
  {
    if constexpr (std::is_integral_v<T>)
    {
      Array<char, 32> buf{};
      auto [ptr, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), value, 10);
      if (ec != std::errc{})
        return String{};
      return String{buf.data(), static_cast<size_t>(ptr - buf.data())};
    }
    else
    {
      Array<char, 128> buf{};
      auto [ptr, ec] = std::to_chars(
          buf.data(),
          buf.data() + buf.size(),
          static_cast<long double>(value),
          fmt,
          precision
          );
      if (ec != std::errc{})
        return String{};
      return String{buf.data(), static_cast<size_t>(ptr - buf.data())};
    }
  }

  inline WString asciiToWide(const char* data, size_t len)
  {
    WString ws;
    ws.reserve(len);
    for (size_t i = 0; i < len; ++i)
      ws.push_back(static_cast<wchar_t>(static_cast<unsigned char>(data[i])));
    return ws;
  }

  template <typename T>
    requires std::is_arithmetic_v<T>
  WString toWString(
      T value,
      std::chars_format fmt = std::chars_format::general,
      int precision         = 8
      )
  {
    if constexpr (std::is_integral_v<T>)
    {
      std::array<char, 32> buf{};
      auto [ptr, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), value, 10);
      if (ec != std::errc{})
        return WString{};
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
        return WString{};
      const size_t len = static_cast<size_t>(ptr - buf.data());
      return asciiToWide(buf.data(), len);
    }
  }
}