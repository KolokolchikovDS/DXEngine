module;
#include <malloc.h>
export module Engine.Foundation.Blob;

namespace efs
{
  export class CBlob
  {
  public:
    CBlob(void* data, size_t size)
      : m_data(data),
        m_size(size)
    {
    }

    ~CBlob()
    {
      if (m_data)
      {
        free(m_data);
        m_data = nullptr;
      }
      m_size = 0;
    }

    const void* data() const
    {
      return m_data;
    }

    size_t size() const
    {
      return m_size;
    }

  private:
    void* m_data;
    size_t m_size;
  };
}