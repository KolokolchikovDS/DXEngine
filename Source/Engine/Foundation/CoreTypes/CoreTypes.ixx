module;
#include <oneapi/tbb/scalable_allocator.h>

#include <boost/unordered/concurrent_node_map.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>
#include <boost/unordered/unordered_node_set.hpp>

export module Engine.Foundation.CoreTypes;
import <vector>;
import <string>;
import <array>;
import <map>;
import <set>;
import <unordered_set>;
import <unordered_map>;
import <deque>;
import <list>;
import <forward_list>;
import <queue>;
import <stack>;
import <bitset>;
import <memory>;
import <cstdint>;

template <typename T>
using DefaultAllocator = tbb::scalable_allocator<T>;

export // VECTOR/ARRAY
{
  template <typename TVal>
  using Vector = std::vector<TVal, DefaultAllocator<TVal>>;

  template <typename TVal, size_t N>
  using Array = std::array<TVal, N>;
}

export // SETS
{
  template <typename TKey, typename TCompare = std::less<TKey>, typename TAlloc = DefaultAllocator<TKey>>
  using Set = std::set<TKey, TCompare, TAlloc>;

  template <
    typename TKey,
    typename THash = std::hash<TKey>,
    typename TKeyEqual = std::equal_to<TKey>,
    typename TAlloc = DefaultAllocator<TKey>>
  using HashSet = std::unordered_set<TKey, THash, TKeyEqual, TAlloc>;

  template <typename TKey, typename TCompare = std::less<TKey>, typename TAlloc = DefaultAllocator<TKey>>
  using MultiSet = std::multiset<TKey, TCompare, TAlloc>;

  template <
    typename TKey,
    typename THash = std::hash<TKey>,
    typename TKeyEqual = std::equal_to<TKey>,
    typename TAlloc = DefaultAllocator<TKey>>
  using MultiHashSet = std::unordered_multiset<TKey, THash, TKeyEqual, TAlloc>;

  template <
    typename TKey,
    typename THash = boost::hash<TKey>,
    typename TKeyEqual = std::equal_to<TKey>,
    typename TAlloc = DefaultAllocator<TKey>>
  using HashFlatSet = boost::unordered_flat_set<TKey, THash, TKeyEqual, TAlloc>;

  template <
    typename TKey,
    typename THash = boost::hash<TKey>,
    typename TKeyEqual = std::equal_to<TKey>,
    typename TAlloc = DefaultAllocator<TKey>>
  using HashNodeSet = boost::unordered_node_set<TKey, THash, TKeyEqual, TAlloc>;
}

export // MAPS
{
  template <
    typename TKey,
    typename TVal,
    typename TCompare = std::less<TKey>,
    typename TAlloc = DefaultAllocator<std::pair<const TKey, TVal>>>
  using Map = std::map<TKey, TVal, TCompare, TAlloc>;

  template <
    typename TKey,
    typename TVal,
    typename THash = std::hash<TKey>,
    typename TKeyEqual = std::equal_to<TKey>,
    typename TAlloc = DefaultAllocator<std::pair<const TKey, TVal>>>
  using HashMap = std::unordered_map<TKey, TVal, THash, TKeyEqual, TAlloc>;

  template <
    typename TKey, typename TVal,
    typename TCompare = std::less<TKey>,
    typename TAlloc = DefaultAllocator<std::pair<const TKey, TVal>>>
  using MultiMap = std::multimap<TKey, TVal, TCompare, TAlloc>;

  template <
    typename TKey,
    typename TVal,
    typename THash = std::hash<TKey>,
    typename TKeyEqual = std::equal_to<TKey>,
    typename TAlloc = DefaultAllocator<std::pair<const TKey, TVal>>>
  using MultiHashMap = std::unordered_multimap<TKey, TVal, THash, TKeyEqual, TAlloc>;

  template <
    typename TKey,
    typename TVal,
    typename THash = boost::hash<TKey>,
    typename TKeyEqual = std::equal_to<TKey>,
    typename TAllocator = DefaultAllocator<std::pair<const TKey, TVal>>>
  using HashFlatMap = boost::unordered_flat_map<TKey, TVal, THash, TKeyEqual, TAllocator>;

  template <
    typename TKey,
    typename TVal,
    typename THash = boost::hash<TKey>,
    typename TKeyEqual = std::equal_to<TKey>,
    typename TAllocator = DefaultAllocator<std::pair<const TKey, TVal>>>
  using HashNodetMap = boost::unordered_node_map<TKey, TVal, THash, TKeyEqual, TAllocator>;
}

export // LISTS/DEQUE
{
  template <typename TVal, typename TAlloc = DefaultAllocator<TVal>>
  using Deque = std::deque<TVal, TAlloc>;

  template <typename TVal, typename TAlloc = DefaultAllocator<TVal>>
  using List = std::list<TVal, TAlloc>;

  template <typename TVal, typename TAlloc = DefaultAllocator<TVal>>
  using ForwardList = std::forward_list<TVal, TAlloc>;
}

export // ADAPTERS
{
  template <typename TVal, typename TContainer = Deque<TVal>>
  using Queue = std::queue<TVal, TContainer>;

  template <typename TVal, typename TContainer = Vector<TVal>, typename TCompare = std::less<TVal>>
  using PriorityQueue = std::priority_queue<TVal, TContainer, TCompare>;

  template <typename TVal, typename TContainer = Deque<TVal>>
  using Stack = std::stack<TVal, TContainer>;
}

export // FLAT CONTAINERS
{
}

export // BIT CONTAINERS
{
  template <std::size_t N>
  using Bitset = std::bitset<N>;

  // DynamicBitset — TODO:  placeholder
  template <typename TBlock = unsigned long long, typename TAlloc = DefaultAllocator<TBlock>>
  using DynamicBitset = std::vector<TBlock, TAlloc>;
}

export // STRING
{
  using String    = std::basic_string<char, std::char_traits<char>, DefaultAllocator<char>>;
  using WString   = std::basic_string<wchar_t, std::char_traits<wchar_t>, DefaultAllocator<wchar_t>>;
  using U8String  = std::basic_string<char8_t, std::char_traits<char8_t>, DefaultAllocator<char8_t>>;
  using U16String = std::basic_string<char16_t, std::char_traits<char16_t>, DefaultAllocator<char16_t>>;
  using U32String = std::basic_string<char32_t, std::char_traits<char32_t>, DefaultAllocator<char32_t>>;
}

export // POINTERS
{
  template <typename TVal, typename TDeleter = std::default_delete<TVal>>
  using UniquePtr = std::unique_ptr<TVal, TDeleter>;

  template <typename TVal, typename TDeleter = std::default_delete<TVal[]>>
  using UniqueArray = std::unique_ptr<TVal[], TDeleter>;

  template <typename TVal>
  using SharedPtr = std::shared_ptr<TVal>;

  template <typename TVal>
  using WeakPtr = std::weak_ptr<TVal>;

  template <typename TVal>
  using ObserverPtr = TVal*;
}

export // ints
{
  using int8  = std::int8_t;
  using int16 = std::int16_t;
  using int32 = std::int32_t;
  using int64 = std::int64_t;

  using uint8  = std::uint8_t;
  using uint16 = std::uint16_t;
  using uint32 = std::uint32_t;
  using uint64 = std::uint64_t;
}