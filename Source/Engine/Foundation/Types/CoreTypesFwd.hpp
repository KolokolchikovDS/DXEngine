#pragma once

#include <array>
#include <bitset>
#include <cstdint>
#include <deque>
#include <forward_list>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <queue>
#include <set>
#include <stack>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <oneapi/tbb/scalable_allocator.h>

#pragma warning(push, 0)
#include <boost/unordered/concurrent_node_map.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>
#include <boost/unordered/unordered_node_set.hpp>
#pragma warning(pop)

namespace core
{
  template <typename T>
  using DefaultAllocator = tbb::scalable_allocator<T>;

  // VECTOR/ARRAY
  template <typename TVal>
  using FVector = std::vector<TVal, DefaultAllocator<TVal>>;

  template <typename TVal, size_t N>
  using FArray = std::array<TVal, N>;

  // SETS
  template <typename TKey, typename TCompare = std::less<TKey>, typename TAlloc = DefaultAllocator<TKey>>
  using FSet = std::set<TKey, TCompare, TAlloc>;

  template <
      typename TKey,
      typename THash     = std::hash<TKey>,
      typename TKeyEqual = std::equal_to<TKey>,
      typename TAlloc    = DefaultAllocator<TKey>>
  using FHashSet = std::unordered_set<TKey, THash, TKeyEqual, TAlloc>;

  template <typename TKey, typename TCompare = std::less<TKey>, typename TAlloc = DefaultAllocator<TKey>>
  using FMultiSet = std::multiset<TKey, TCompare, TAlloc>;

  template <
      typename TKey,
      typename THash     = std::hash<TKey>,
      typename TKeyEqual = std::equal_to<TKey>,
      typename TAlloc    = DefaultAllocator<TKey>>
  using FMultiHashSet = std::unordered_multiset<TKey, THash, TKeyEqual, TAlloc>;

  template <
      typename TKey,
      typename THash     = boost::hash<TKey>,
      typename TKeyEqual = std::equal_to<TKey>,
      typename TAlloc    = DefaultAllocator<TKey>>
  using FHashFlatSet = boost::unordered_flat_set<TKey, THash, TKeyEqual, TAlloc>;

  template <
      typename TKey,
      typename THash     = boost::hash<TKey>,
      typename TKeyEqual = std::equal_to<TKey>,
      typename TAlloc    = DefaultAllocator<TKey>>
  using FHashNodeSet = boost::unordered_node_set<TKey, THash, TKeyEqual, TAlloc>;

  // MAPS
  template <
      typename TKey,
      typename TVal,
      typename TCompare = std::less<TKey>,
      typename TAlloc   = DefaultAllocator<std::pair<const TKey, TVal>>>
  using FMap = std::map<TKey, TVal, TCompare, TAlloc>;

  template <
      typename TKey,
      typename TVal,
      typename THash     = std::hash<TKey>,
      typename TKeyEqual = std::equal_to<TKey>,
      typename TAlloc    = DefaultAllocator<std::pair<const TKey, TVal>>>
  using FHashMap = std::unordered_map<TKey, TVal, THash, TKeyEqual, TAlloc>;

  template <
      typename TKey,
      typename TVal,
      typename TCompare = std::less<TKey>,
      typename TAlloc   = DefaultAllocator<std::pair<const TKey, TVal>>>
  using FMultiMap = std::multimap<TKey, TVal, TCompare, TAlloc>;

  template <
      typename TKey,
      typename TVal,
      typename THash     = std::hash<TKey>,
      typename TKeyEqual = std::equal_to<TKey>,
      typename TAlloc    = DefaultAllocator<std::pair<const TKey, TVal>>>
  using FMultiHashMap = std::unordered_multimap<TKey, TVal, THash, TKeyEqual, TAlloc>;

  template <
      typename TKey,
      typename TVal,
      typename THash      = boost::hash<TKey>,
      typename TKeyEqual  = std::equal_to<TKey>,
      typename TAllocator = DefaultAllocator<std::pair<const TKey, TVal>>>
  using FHashFlatMap = boost::unordered_flat_map<TKey, TVal, THash, TKeyEqual, TAllocator>;

  template <
      typename TKey,
      typename TVal,
      typename THash      = boost::hash<TKey>,
      typename TKeyEqual  = std::equal_to<TKey>,
      typename TAllocator = DefaultAllocator<std::pair<const TKey, TVal>>>
  using FHashNodetMap = boost::unordered_node_map<TKey, TVal, THash, TKeyEqual, TAllocator>;

  // LISTS/DEQUE
  template <typename TVal, typename TAlloc = DefaultAllocator<TVal>>
  using FDeque = std::deque<TVal, TAlloc>;

  template <typename TVal, typename TAlloc = DefaultAllocator<TVal>>
  using FList = std::list<TVal, TAlloc>;

  template <typename TVal, typename TAlloc = DefaultAllocator<TVal>>
  using FForwardList = std::forward_list<TVal, TAlloc>;

  // ADAPTERS
  template <typename TVal, typename TContainer = FDeque<TVal>>
  using FQueue = std::queue<TVal, TContainer>;

  template <typename TVal, typename TContainer = FVector<TVal>, typename TCompare = std::less<TVal>>
  using FPriorityQueue = std::priority_queue<TVal, TContainer, TCompare>;

  template <typename TVal, typename TContainer = FDeque<TVal>>
  using FStack = std::stack<TVal, TContainer>;

  // BIT CONTAINERS
  template <std::size_t N>
  using FBitset = std::bitset<N>;

  // STRING
  using FString     = std::basic_string<char, std::char_traits<char>, DefaultAllocator<char>>;
  using FWString    = std::basic_string<wchar_t, std::char_traits<wchar_t>, DefaultAllocator<wchar_t>>;
  using FU8String   = std::basic_string<char8_t, std::char_traits<char8_t>, DefaultAllocator<char8_t>>;
  using FU16String  = std::basic_string<char16_t, std::char_traits<char16_t>, DefaultAllocator<char16_t>>;
  using FU32String  = std::basic_string<char32_t, std::char_traits<char32_t>, DefaultAllocator<char32_t>>;
  using FStringView = std::basic_string_view<char>;

  // POINTERS
  template <typename TVal, typename TDeleter = std::default_delete<TVal>>
  using FUniquePtr = std::unique_ptr<TVal, TDeleter>;

  template <typename TVal, typename TDeleter = std::default_delete<TVal[]>>
  using FUniqueArray = std::unique_ptr<TVal[], TDeleter>;

  template <typename TVal>
  using FSharedPtr = std::shared_ptr<TVal>;

  template <typename TVal>
  using FWeakPtr = std::weak_ptr<TVal>;

  template <typename TVal>
  using FObserverPtr = TVal*;

  template <class T, class... TArgs>
    requires(!std::is_array_v<T>)
  [[nodiscard]] FUniquePtr<T> makeUniquePtr(TArgs&&... args)
  {
    return FUniquePtr<T>(new T(std::forward<TArgs>(args)...));
  }

  template <class T>
    requires(std::is_unbounded_array_v<T>)
  [[nodiscard]] FUniqueArray<std::remove_extent_t<T>> makeUniquePtr(std::size_t n)
  {
    using U = std::remove_extent_t<T>;
    return FUniqueArray<U>(new U[n]());
  }

  template <class T, class... TArgs>
    requires(std::is_bounded_array_v<T>)
  FUniquePtr<T> makeUniquePtr(TArgs&&...) = delete;

  template <class T, class... TArgs>
    requires(!std::is_array_v<T>)
  [[nodiscard]] FSharedPtr<T> makeSharedPtr(TArgs&&... args)
  {
    return std::make_shared<T>(std::forward<TArgs>(args)...);
  }

  template <class T>
    requires(std::is_unbounded_array_v<T>)
  [[nodiscard]] FSharedPtr<T> makeSharedPtr(std::size_t n)
  {
    using U = std::remove_extent_t<T>;
    return std::make_shared<U[]>(n);
  }

  template <class T, class... TArgs>
    requires(std::is_bounded_array_v<T>)
  FSharedPtr<T> makeSharedPtr(TArgs&&...) = delete;

  // INT TYPES
  using int8   = std::int8_t;
  using int16  = std::int16_t;
  using int32  = std::int32_t;
  using int64  = std::int64_t;
  using uint8  = std::uint8_t;
  using uint16 = std::uint16_t;
  using uint32 = std::uint32_t;
  using uint64 = std::uint64_t;

  using TickFunction = std::function<void(float)>;

  struct TimerResult
  {
    size_t fps     = 0;
    double dt      = 0.0;
    double cpuTime = 0.0;
    double gpuTime = 0.0;
    double mspf    = 0.0;
    double waitTime = 0.0;
  };
}