module;
#include "Core/AttributeMacros.h"
export module Engine.Foundation.TupleUtils;
import  <tuple>;

export namespace utils
{
  template <typename...>
  inline constexpr auto is_unique = std::true_type{};

  template <typename T, typename... Rest>
  inline constexpr auto is_unique<T, Rest...> = std::bool_constant<(!std::is_same_v<T, Rest> && ...) && is_unique<Rest...>>{};

  template <typename T, typename U, typename... Us>
  constexpr auto getIndexImpl()
  {
    if constexpr (std::is_same<T, U>::value)
      return 0;
    else
    {
      static_assert(sizeof...(Us) > 0, "This tuple does not have that type");
      return 1 + getIndexImpl<T, Us...>();
    }
  }

  template <typename T, typename U, typename... Us>
  constexpr auto getIndex(const std::tuple<U, Us...>&)
  {
    static_assert(is_unique<U, Us...>, "getIndex should only be called on tuples with unique types.");
    return getIndexImpl<T, U, Us...>();
  }

  template <typename T, typename... Ts>
  constexpr size_t index_of_v = getIndexImpl<T, Ts...>();

  template <typename Tuple, typename Func, std::size_t... Is>
  INLINE_CONSTEXPR void visitTupleImpl(Tuple&& t, size_t index, Func&& f, std::index_sequence<Is...>)
  {
    using Trampoline                    = void (*)(Tuple&&, Func&&);
    static constexpr Trampoline table[] = {[](Tuple&& tup, Func&& func) { func(std::get<Is>(std::forward<Tuple>(tup))); }...};
    table[index](std::forward<Tuple>(t), std::forward<Func>(f));
  }
  template <typename Tuple, typename Func>
  INLINE_CONSTEXPR void visitTupleAt(Tuple&& tup, size_t idx, Func&& func)
  {
    using TupleType     = std::remove_reference_t<Tuple>;
    constexpr auto size = std::tuple_size_v<TupleType>;
    visitTupleImpl(std::forward<Tuple>(tup), idx, std::forward<Func>(func), std::make_index_sequence<size>{});
  }
}