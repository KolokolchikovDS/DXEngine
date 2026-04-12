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
        [&](const tbb::blocked_range<size_t>& r)
        {
          for (size_t i = r.begin(); i != r.end(); ++i)
            func(range[i]);
        }
        );
  }
}