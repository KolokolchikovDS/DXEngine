export module Engine.Runtime.Gameplay.Ecs.TypeTraits;

import Engine.Runtime.Gameplay.Ecs.Entity;

import <tuple>;
import <type_traits>;
import <string_view>;


export namespace ecs
{
  template <typename U, typename... Ts>
  concept AnyOf = (std::is_same_v<U, Ts> || ...);

  template <typename U, typename... T>
  struct contains : std::disjunction<std::is_same<U, T>...>
  {
  };

  template <typename U, typename... T>
  inline constexpr bool contains_v = contains<U, T...>::value;

  template <typename T>
  struct archetype_traits;

  template <template <typename...> class ArchetypeType, typename... Components>
  struct archetype_traits<ArchetypeType<Components...>>
  {
    template <typename Comp>
    static constexpr bool has_component = contains_v<Comp, Components...>;
    using Layout                        = std::tuple<Components...>;
  };

  template <typename TArch, typename... QueryComponents>
  concept HasAllComponents = (archetype_traits<TArch>::template has_component<QueryComponents> && ...);

  template <typename TArch, typename... Args>
  concept ExactComponentOrder = std::is_same_v<typename archetype_traits<TArch>::Layout, std::tuple<std::remove_cvref_t<Args>...>>;

  template <typename U, typename... T>
  static constexpr bool loc_contains_v = (std::is_same_v<U, T> || ...);

  template <typename F>
  struct function_traits;

  template <typename ClassType, typename Ret, typename... Args>
  struct function_traits<Ret (ClassType::*)(Args...) const>
  {
    using args_tuple = std::tuple<Args...>;
  };

  template <typename ClassType, typename Ret, typename... Args>
  struct function_traits<Ret (ClassType::*)(Args...)>
  {
    using args_tuple = std::tuple<Args...>;
  };

  template <typename Ret, typename... Args>
  struct function_traits<Ret (*)(Args...)>
  {
    using args_tuple = std::tuple<Args...>;
  };

  template <typename T>
  struct is_component : std::false_type
  {
  };

  template <typename T>
  concept IsComponent = is_component<std::remove_cvref_t<T>>::value;

  
  template <typename Tuple>
  struct SystemSignatureCheck : std::false_type
  {
  };

  template <typename First, typename... Rest>
  struct SystemSignatureCheck<std::tuple<First, Rest...>>
  {
    static constexpr bool first_is_id         = std::is_same_v<std::remove_cvref_t<First>, EntityId>;
    static constexpr bool rest_are_components = (IsComponent<Rest> && ...);
    static constexpr bool value               = first_is_id && rest_are_components;
  };

  template <>
  struct SystemSignatureCheck<std::tuple<>> : std::false_type
  {
  };

  template <typename Func>
  concept ValidEcsSystem = requires { typename function_traits<decltype(&std::remove_reference_t<Func>::operator())>::args_tuple; }
                           && SystemSignatureCheck<typename function_traits<decltype(&std::remove_reference_t<Func>::operator()
                           )>::args_tuple>::value;

  template <typename... Ts>
  concept AllAreComponents = (IsComponent<Ts> && ...);

  template <typename... Types>
  concept IsStringView = (std::is_same_v<std::decay<Types>, std::string_view> && ...);

  template <typename T>
  concept StringViewLike = std::is_convertible_v<T, std::string_view>;
}