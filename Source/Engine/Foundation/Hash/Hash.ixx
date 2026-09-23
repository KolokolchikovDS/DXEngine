module;
#include <algorithm>
#include <cstddef>
#include <cstdint>

export module Engine.Foundation.Hash;

import Engine.Foundation.CoreTypes;

export namespace core
{
  // FNV-1a, the primitive the engine already keys asset caches by (importer fingerprints, material and
  // texture cache keys), kept in one place so a cooked asset file can reuse the exact same values.
  inline constexpr uint64 c_hashFnvOffset = 1469598103934665603ull;
  inline constexpr uint64 c_hashFnvPrime  = 1099511628211ull;

  // Size of one sampling window of contentFingerprint below.
  inline constexpr size_t c_fingerprintWindowBytes = 4096;

  [[nodiscard]] inline uint64 hashBytes(uint64 hash, const void* data, size_t size) noexcept
  {
    const auto* bytes = static_cast<const std::byte*>(data);
    for (size_t idx = 0; idx < size; ++idx)
    {
      hash ^= static_cast<uint64>(bytes[idx]);
      hash *= c_hashFnvPrime;
    }
    return hash;
  }

  [[nodiscard]] inline uint64 hashBytes(const void* data, size_t size) noexcept
  {
    return hashBytes(c_hashFnvOffset, data, size);
  }

  [[nodiscard]] inline uint64 hashCombine(uint64 hash, uint64 value) noexcept
  {
    hash ^= value;
    hash *= c_hashFnvPrime;
    return hash;
  }

  // Size prefix followed by bytes: the same thing hashCombine does for one machine word, spelled out
  // because a fingerprint hashes the source size as its first input.
  [[nodiscard]] inline uint64 hashPrefix(uint64 value) noexcept
  {
    return hashBytes(c_hashFnvOffset, &value, sizeof(value));
  }

  // Sampled content fingerprint of an in-memory buffer: the size plus three 4 KB windows (head, middle,
  // tail) instead of a full pass. Deliberately a cache key, not a checksum - the value for a given
  // buffer must stay stable, which is why the window layout is fixed here and nowhere else.
  [[nodiscard]] inline uint64 contentFingerprint(const void* data, size_t size) noexcept
  {
    uint64 hash = hashPrefix(static_cast<uint64>(size));
    if (size == 0)
      return hash;

    const auto* bytes    = static_cast<const std::byte*>(data);
    const size_t window  = std::min(c_fingerprintWindowBytes, size);
    hash                 = hashBytes(hash, bytes, window);
    hash                 = hashBytes(hash, bytes + (size - window) / 2, window);
    if (size > window * 2)
      hash = hashBytes(hash, bytes + size - window, window);

    return hash;
  }
}
