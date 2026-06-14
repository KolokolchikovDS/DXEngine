module;

#include "CoreTypesFwd.hpp"

export module Engine.Foundation.CoreTypes;

export using core::DefaultAllocator;

export using core::FVector;
export using core::FArray;

export using core::FSet;
export using core::FHashSet;
export using core::FMultiSet;
export using core::FMultiHashSet;
export using core::FHashFlatSet;
export using core::FHashNodeSet;

export using core::FMap;
export using core::FHashMap;
export using core::FMultiMap;
export using core::FMultiHashMap;
export using core::FHashFlatMap;
export using core::FHashNodetMap;

export using core::FDeque;
export using core::FList;
export using core::FForwardList;

export using core::FQueue;
export using core::FPriorityQueue;
export using core::FStack;

export using core::FBitset;

export using core::FString;
export using core::FWString;
export using core::FU8String;
export using core::FU16String;
export using core::FU32String;
export using core::FStringView;

export using core::FUniquePtr;
export using core::FUniqueArray;
export using core::FSharedPtr;
export using core::FWeakPtr;
export using core::FObserverPtr;

export using core::makeUniquePtr;
export using core::makeSharedPtr;

export using core::int8;
export using core::int16;
export using core::int32;
export using core::int64;
export using core::uint8;
export using core::uint16;
export using core::uint32;
export using core::uint64;

export using core::TickFunction;

export using core::TimerResult;