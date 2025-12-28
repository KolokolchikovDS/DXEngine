export module Engine.Foundation.InstanceIndexManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.InstanceId;

namespace core
{
  export class CInstanceIndexManager
  {
  public:
    CInstanceIndexManager() = default;

    CInstanceId nextIndex() noexcept
    {
      if (m_releasedIndices.empty())
        return m_nextFreeIndex++;

      const auto index = m_releasedIndices.front();
      m_releasedIndices.pop();
      return index;
    }

    void releaseIndex(core::CInstanceId id)
    {
      m_releasedIndices.push(id);
    }

    void clear()
    {
      m_nextFreeIndex = core::CInstanceId{0};
      m_releasedIndices = FQueue<core::CInstanceId>{};
    }

  private:
    core::CInstanceId m_nextFreeIndex{0};
    FQueue<core::CInstanceId> m_releasedIndices;
  };
}