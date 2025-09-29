export module Engine.Graphics.GraphicsEngine.Mesh:Data;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <algorithm>;
import <ranges>;

export namespace gfx
{
  struct SVertex
  {
    SVertex() = default;

    SVertex(const Vec3& p, const Vec3& n, const Vec3& t, const Vec2& uv)
      : pos(p),
        normal(n),
        tangent(t),
        texUV(uv)
    {
    }

    SVertex(float px, float py, float pz, float nx, float ny, float nz, float tx, float ty, float tz, float u, float v)
      : pos(px, py, pz),
        normal(nx, ny, nz),
        tangent(tx, ty, tz),
        texUV(u, v)
    {
    }

    Vec3 pos;
    Vec3 normal;
    Vec3 tangent;
    Vec2 texUV;
  };
    
  struct SMeshData
  {
    FVector<SVertex> vertices;
    FVector<uint32> indices32;
    uint64 hashSum = 0u;
    
    FVector<uint16>& getIndices16()
    {
      if (m_indices16.size() != indices32.size())
      {
        m_indices16.clear();
        if (!indices32.empty())
        {
          const auto maxIt = std::ranges::max_element(indices32);
          if (*maxIt > std::numeric_limits<uint16>::max())
          {
            logError("Too many indices for 16-bit index buffer");
            m_indices16.clear();
            return m_indices16;
          }
          m_indices16.resize(indices32.size());
          for (size_t i = 0; i < indices32.size(); ++i)
            m_indices16[i] = static_cast<uint16>(indices32[i]);
        }
      }
      return m_indices16;
    }

  private:
    FVector<uint16> m_indices16;
  };
}