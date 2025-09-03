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
}