module;
#include <algorithm>
#include <charconv>
#include <string_view>
export module Engine.Foundation.TextUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.StringUtils;

namespace text
{
  export inline Vec4 padRect(Vec4 rect, float padding) noexcept
  {
    rect.x() -= padding;
    rect.y() -= padding;
    rect.z() += 2.0f * padding;
    rect.w() += 2.0f * padding;
    return rect;
  }

  export inline Vec4 mergeRects(Vec4 first, Vec4 second) noexcept
  {
    const float left   = std::min(first.x(), second.x());
    const float top    = std::min(first.y(), second.y());
    const float right  = std::max(first.x() + first.z(), second.x() + second.z());
    const float bottom = std::max(first.y() + first.w(), second.y() + second.w());
    return Vec4{left, top, right - left, bottom - top};
  }

  export inline void appendU32Ascii(FU32String& out, FStringView ascii)
  {
    for (const char character : ascii)
      out.push_back(static_cast<char32_t>(static_cast<unsigned char>(character)));
  }

  export inline void appendU32MB(FU32String& out, uint64 bytes)
  {
    utils::appendU32String(out, static_cast<double>(bytes) / (1024.0 * 1024.0), std::chars_format::fixed, 0);
  }

  export inline void appendU32Bytes(FU32String& out, uint64 bytes)
  {
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    if (mb >= 1024.0)
    {
      utils::appendU32String(out, mb / 1024.0, std::chars_format::fixed, 2);
      out += U" GB";
    }
    else
    {
      appendU32MB(out, bytes);
      out += U" MB";
    }
  }
}