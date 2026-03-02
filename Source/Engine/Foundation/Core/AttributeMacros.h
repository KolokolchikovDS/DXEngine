#pragma once

#if defined(_MSC_VER)
#  define INLINE_CONSTEXPR __forceinline constexpr
#elif defined(__GNUC__) || defined(__clang__)
#  define INLINE_CONSTEXPR [[gnu::always_inline]] inline constexpr
#else
#  define INLINE_CONSTEXPR inline constexpr
#endif


#if defined(_MSC_VER)
#  define ND_INLINE_CONSTEXPR __forceinline constexpr [[nodiscard]]
#elif defined(__GNUC__) || defined(__clang__)
#  define ND_INLINE_CONSTEXPR [[gnu::always_inline]] inline constexpr [[nodiscard]]
#else
#  define ND_INLINE_CONSTEXPR inline constexpr [[nodiscard]]
#endif