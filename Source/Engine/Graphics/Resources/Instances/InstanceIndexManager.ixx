export module Engine.Graphics.InstanceDataManager:IndexManager;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CInstanceIndexManager
  {
  public:
    CInstanceIndexManager() = default;

    int32 nextIndex() noexcept
    {
      if (m_releasedIndices.empty())
        return m_nextFreeIndex++;

      const auto index = m_releasedIndices.front();
      m_releasedIndices.pop();
      return index;
    }

    void releaseIndex(int32 id)
    {
      m_releasedIndices.push(id);
    }

    void clear()
    {
      m_nextFreeIndex = 0;
      m_releasedIndices = FQueue<int32>{};
    }

  private:
    int32 m_nextFreeIndex = 0;
    FQueue<int32> m_releasedIndices;
  };
}