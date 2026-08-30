module;
#include <tbb/tbb.h>
export module Engine.Foundation.TbbUtils;


export namespace utils
{
  template <typename TRange, typename TFunc>
  void parallelFor(const TRange& range, TFunc&& func)
  {
    tbb::parallel_for(
        tbb::blocked_range<size_t>(0, range.size()),
        [&](const auto& r)
        {
          for (size_t index = r.begin(); index != r.end(); ++index)
            func(index);
        });
  }
}