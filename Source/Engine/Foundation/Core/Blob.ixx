module;
#include <malloc.h>
export module Engine.Foundation.Blob;

import Engine.Foundation.CoreTypes;
import <cstddef>;
import <cstring>;
import <utility>;

namespace core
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
    
    CBlob(const CBlob&) = delete;
    CBlob& operator=(const CBlob&) = delete;

    CBlob(CBlob&& other) noexcept
      : m_data(std::exchange(other.m_data, nullptr))
      , m_size(std::exchange(other.m_size, size_t{0}))
    {
    }

    CBlob& operator=(CBlob&& other) noexcept
    {
      if (this != &other)
      {
        std::free(m_data);
        m_data = std::exchange(other.m_data, nullptr);
        m_size = std::exchange(other.m_size, size_t{0});
      }
      return *this;
    }

    const void* data() const
    {
      return m_data;
    }

    size_t size() const
    {
      return m_size;
    }

    bool isEmpty() const noexcept { return m_size == 0; }
    
    FVector<std::byte> toVector() const
    {
      FVector<std::byte> result(m_size);

      if (m_size != 0)
        std::memcpy(result.data(), m_data, m_size);
      
      return result;
    }

  private:
    void* m_data;
    size_t m_size;
  };
}