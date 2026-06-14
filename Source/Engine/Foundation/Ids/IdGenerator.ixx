module;
#include <atomic>
export module Engine.Foundation.SequenceIdGenerator;
import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;


namespace core
{
  export class CSequenceIdGenerator
  {
  public:
    explicit CSequenceIdGenerator(IdType startId)
      : m_lastId{startId}
    {
    }

    IdType nextId() noexcept { return m_lastId.fetch_add(1, std::memory_order_relaxed); }

  private:
    std::atomic<IdType> m_lastId;
  };
}