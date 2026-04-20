export module Engine.Runtime.Assets.MeshManager:PrimitiveGenerator;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import <algorithm>;
import <cassert>;
import <cmath>;

namespace asset
{
  export core::SMeshRawData createBoxGeometry(float width, float height, float depth, int32 numSubdivisions = 2);
  export core::SMeshRawData createSphereGeometry(float radius, int32 sliceCount, int32 stackCount);
  export core::SMeshRawData createGeosphereGeometry(float radius, int numSubdivisions = 6);
  export core::SMeshRawData createCylinderGeometry(float bottomRadius, float topRadius, float height, int32 sliceCount, int32 stackCount);
  export core::SMeshRawData createGridGeometry(float width, float depth, int32 m, int32 n);
}

namespace
{
  core::SVertex midPoint(const core::SVertex& v0, const core::SVertex& v1)
  {
    core::SVertex v;
    v.pos     = (v0.pos + v1.pos) * 0.5f;
    v.normal  = ((v0.normal + v1.normal) * 0.5f).normalize();
    v.tangent = ((v0.tangent + v1.tangent) * 0.5f).normalize();
    v.texUV   = (v0.texUV + v1.texUV) * 0.5f;
    return v;
  }

  void subdivide(core::SMeshRawData& meshData)
  {
    core::SMeshRawData inputCopy = meshData;

    meshData.vertices.resize(0);
    meshData.indices.resize(0);

    int32 numTris = static_cast<int32>(inputCopy.indices.size()) / 3;
    for (int32 i = 0; i < numTris; ++i)
    {
      core::SVertex v0 = inputCopy.vertices[static_cast<size_t>(inputCopy.indices[static_cast<size_t>(i) * 3 + 0])];
      core::SVertex v1 = inputCopy.vertices[static_cast<size_t>(inputCopy.indices[static_cast<size_t>(i) * 3 + 1])];
      core::SVertex v2 = inputCopy.vertices[static_cast<size_t>(inputCopy.indices[static_cast<size_t>(i) * 3 + 2])];

      core::SVertex m0 = midPoint(v0, v1);
      core::SVertex m1 = midPoint(v1, v2);
      core::SVertex m2 = midPoint(v0, v2);

      meshData.vertices.push_back(v0); // 0
      meshData.vertices.push_back(v1); // 1
      meshData.vertices.push_back(v2); // 2
      meshData.vertices.push_back(m0); // 3
      meshData.vertices.push_back(m1); // 4
      meshData.vertices.push_back(m2); // 5

      meshData.indices.push_back(static_cast<uint32>(i * 6 + 0));
      meshData.indices.push_back(static_cast<uint32>(i * 6 + 3));
      meshData.indices.push_back(static_cast<uint32>(i * 6 + 5));

      meshData.indices.push_back(static_cast<uint32>(i * 6 + 3));
      meshData.indices.push_back(static_cast<uint32>(i * 6 + 4));
      meshData.indices.push_back(static_cast<uint32>(i * 6 + 5));

      meshData.indices.push_back(static_cast<uint32>(i * 6 + 5));
      meshData.indices.push_back(static_cast<uint32>(i * 6 + 4));
      meshData.indices.push_back(static_cast<uint32>(i * 6 + 2));

      meshData.indices.push_back(static_cast<uint32>(i * 6 + 3));
      meshData.indices.push_back(static_cast<uint32>(i * 6 + 1));
      meshData.indices.push_back(static_cast<uint32>(i * 6 + 4));
    }
  }

  void buildCylinderTopCap(
      float topRadius,
      float height,
      int32 sliceCount,
      core::SMeshRawData& meshData)
  {
    int32 baseIndex = static_cast<int32>(meshData.vertices.size());

    float y      = 0.5f * height;
    float dTheta = 2.0f * math::c_pi / static_cast<float>(sliceCount);

    for (int32 i = 0; i <= sliceCount; ++i)
    {
      float float_i = static_cast<float>(i);
      float x       = topRadius * std::cos(float_i * dTheta);
      float z       = topRadius * std::sin(float_i * dTheta);

      float denom = std::max(topRadius, 1e-6f);
      float u     = x / (2.0f * denom) + 0.5f;
      float v     = z / (2.0f * denom) + 0.5f;

      meshData.vertices.push_back(core::SVertex(x, y, z, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, u, v));
    }

    meshData.vertices.push_back(core::SVertex(0.0f, y, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.5f, 0.5f));

    int32 centerIndex = static_cast<int32>(meshData.vertices.size()) - 1;

    for (int32 i = 0; i < sliceCount; ++i)
    {
      meshData.indices.push_back(static_cast<uint32>(centerIndex));
      meshData.indices.push_back(static_cast<uint32>(baseIndex + i + 1));
      meshData.indices.push_back(static_cast<uint32>(baseIndex + i));
    }
  }

  void buildCylinderBottomCap(
      float bottomRadius,
      float height,
      int32 sliceCount,
      core::SMeshRawData& meshData)
  {
    int32 baseIndex = static_cast<int32>(meshData.vertices.size());
    float y         = -0.5f * height;

    float dTheta = 2.0f * math::c_pi / static_cast<float>(sliceCount);
    for (int32 i = 0; i <= sliceCount; ++i)
    {
      float float_i = static_cast<float>(i);
      float x       = bottomRadius * std::cos(float_i * dTheta);
      float z       = bottomRadius * std::sin(float_i * dTheta);

      float u = x / height + 0.5f;
      float v = z / height + 0.5f;

      meshData.vertices.push_back(core::SVertex(x, y, z, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, u, v));
    }

    meshData.vertices.push_back(core::SVertex(0.0f, y, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.5f, 0.5f));

    int32 centerIndex = static_cast<int32>(meshData.vertices.size()) - 1;

    for (int32 i = 0; i < sliceCount; ++i)
    {
      meshData.indices.push_back(static_cast<uint32>(centerIndex));
      meshData.indices.push_back(static_cast<uint32>(baseIndex + i));
      meshData.indices.push_back(static_cast<uint32>(baseIndex + i + 1));
    }
  }
}

core::SMeshRawData asset::createBoxGeometry(float width, float height, float depth, int32 numSubdivisions)
{
  core::SMeshRawData meshData;
  meshData.vertices.reserve(24);

  core::SVertex v[24];

  float w2 = 0.5f * width;
  float h2 = 0.5f * height;
  float d2 = 0.5f * depth;

  v[0] = core::SVertex(-w2, -h2, -d2, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  v[1] = core::SVertex(-w2, +h2, -d2, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  v[2] = core::SVertex(+w2, +h2, -d2, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f);
  v[3] = core::SVertex(+w2, -h2, -d2, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f);

  v[4] = core::SVertex(-w2, -h2, +d2, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f);
  v[5] = core::SVertex(+w2, -h2, +d2, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  v[6] = core::SVertex(+w2, +h2, +d2, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  v[7] = core::SVertex(-w2, +h2, +d2, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f);

  v[8]  = core::SVertex(-w2, +h2, -d2, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  v[9]  = core::SVertex(-w2, +h2, +d2, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  v[10] = core::SVertex(+w2, +h2, +d2, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f);
  v[11] = core::SVertex(+w2, +h2, -d2, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f);

  v[12] = core::SVertex(-w2, -h2, -d2, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f);
  v[13] = core::SVertex(+w2, -h2, -d2, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  v[14] = core::SVertex(+w2, -h2, +d2, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  v[15] = core::SVertex(-w2, -h2, +d2, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f);

  v[16] = core::SVertex(-w2, -h2, +d2, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f);
  v[17] = core::SVertex(-w2, +h2, +d2, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);
  v[18] = core::SVertex(-w2, +h2, -d2, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f);
  v[19] = core::SVertex(-w2, -h2, -d2, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f, 1.0f);

  v[20] = core::SVertex(+w2, -h2, -d2, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f);
  v[21] = core::SVertex(+w2, +h2, -d2, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
  v[22] = core::SVertex(+w2, +h2, +d2, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
  v[23] = core::SVertex(+w2, -h2, +d2, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);

  meshData.vertices.assign(&v[0], &v[24]);

  meshData.indices.reserve(36);
  uint32 i[36]; // Изменено на uint32 для соответствия IndexType

  i[0]  = 0;
  i[1]  = 1;
  i[2]  = 2;
  i[3]  = 0;
  i[4]  = 2;
  i[5]  = 3;
  i[6]  = 4;
  i[7]  = 5;
  i[8]  = 6;
  i[9]  = 4;
  i[10] = 6;
  i[11] = 7;
  i[12] = 8;
  i[13] = 9;
  i[14] = 10;
  i[15] = 8;
  i[16] = 10;
  i[17] = 11;
  i[18] = 12;
  i[19] = 13;
  i[20] = 14;
  i[21] = 12;
  i[22] = 14;
  i[23] = 15;
  i[24] = 16;
  i[25] = 17;
  i[26] = 18;
  i[27] = 16;
  i[28] = 18;
  i[29] = 19;
  i[30] = 20;
  i[31] = 21;
  i[32] = 22;
  i[33] = 20;
  i[34] = 22;
  i[35] = 23;

  meshData.indices.assign(&i[0], &i[36]);

  numSubdivisions = std::min<int32>(numSubdivisions, 6);

  for (int32 idx = 0; idx < numSubdivisions; ++idx)
    subdivide(meshData);

  return meshData;
}

core::SMeshRawData asset::createSphereGeometry(float radius, int32 sliceCount, int32 stackCount)
{
  core::SMeshRawData meshData;
  meshData.vertices.reserve(static_cast<size_t>(2 + (stackCount - 1) * (sliceCount + 1)));
  meshData.indices.reserve(static_cast<size_t>(6 * (stackCount - 1) * sliceCount));

  core::SVertex topSVertex(0.0f, +radius, 0.0f, 0.0f, +1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  core::SVertex bottomSVertex(0.0f, -radius, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);

  meshData.vertices.push_back(topSVertex);

  float phiStep   = math::c_pi / static_cast<float>(stackCount);
  float thetaStep = 2.0f * math::c_pi / static_cast<float>(sliceCount);

  for (int32 i = 1; i <= stackCount - 1; ++i)
  {
    float phi = static_cast<float>(i) * phiStep;

    for (int32 j = 0; j <= sliceCount; ++j)
    {
      float theta = static_cast<float>(j) * thetaStep;

      core::SVertex v;

      v.pos.x() = radius * std::sin(phi) * std::cos(theta);
      v.pos.y() = radius * std::cos(phi);
      v.pos.z() = radius * std::sin(phi) * std::sin(theta);

      v.tangent.x() = -radius * std::sin(phi) * std::sin(theta);
      v.tangent.y() = 0.0f;
      v.tangent.z() = +radius * std::sin(phi) * std::cos(theta);
      v.tangent     = v.tangent.normalize();

      v.normal    = v.pos.normalize();
      v.texUV.x() = theta / (math::c_pi * 2.0f);
      v.texUV.y() = phi / math::c_pi;

      meshData.vertices.push_back(v);
    }
  }

  meshData.vertices.push_back(bottomSVertex);

  for (int32 i = 1; i <= sliceCount; ++i)
  {
    meshData.indices.push_back(0);
    meshData.indices.push_back(static_cast<uint32>(i + 1));
    meshData.indices.push_back(static_cast<uint32>(i));
  }

  int32 baseIndex        = 1;
  int32 ringSVertexCount = sliceCount + 1;
  for (int32 i = 0; i < stackCount - 2; ++i)
  {
    for (int32 j = 0; j < sliceCount; ++j)
    {
      meshData.indices.push_back(static_cast<uint32>(baseIndex + i * ringSVertexCount + j));
      meshData.indices.push_back(static_cast<uint32>(baseIndex + i * ringSVertexCount + j + 1));
      meshData.indices.push_back(static_cast<uint32>(baseIndex + (i + 1) * ringSVertexCount + j));

      meshData.indices.push_back(static_cast<uint32>(baseIndex + (i + 1) * ringSVertexCount + j));
      meshData.indices.push_back(static_cast<uint32>(baseIndex + i * ringSVertexCount + j + 1));
      meshData.indices.push_back(static_cast<uint32>(baseIndex + (i + 1) * ringSVertexCount + j + 1));
    }
  }

  int32 southPoleIndex = static_cast<int32>(meshData.vertices.size()) - 1;

  baseIndex = southPoleIndex - ringSVertexCount;

  for (int32 i = 0; i < sliceCount; ++i)
  {
    meshData.indices.push_back(static_cast<uint32>(southPoleIndex));
    meshData.indices.push_back(static_cast<uint32>(baseIndex + i));
    meshData.indices.push_back(static_cast<uint32>(baseIndex + i + 1));
  }

  return meshData;
}

core::SMeshRawData asset::createGeosphereGeometry(float radius, int numSubdivisions)
{
  core::SMeshRawData meshData;

  const float X = 0.525731f;
  const float Z = 0.850651f;

  Vec3 pos[12] =
  {
      Vec3(-X, 0.0f, Z), Vec3(X, 0.0f, Z),
      Vec3(-X, 0.0f, -Z), Vec3(X, 0.0f, -Z),
      Vec3(0.0f, Z, X), Vec3(0.0f, Z, -X),
      Vec3(0.0f, -Z, X), Vec3(0.0f, -Z, -X),
      Vec3(Z, X, 0.0f), Vec3(-Z, X, 0.0f),
      Vec3(Z, -X, 0.0f), Vec3(-Z, -X, 0.0f)
  };

  uint32 k[60] = // Изменено на uint32
  {
      1, 4, 0, 4, 9, 0, 4, 5, 9, 8, 5, 4, 1, 8, 4,
      1, 10, 8, 10, 3, 8, 8, 3, 5, 3, 2, 5, 3, 7, 2,
      3, 10, 7, 10, 6, 7, 6, 11, 7, 6, 0, 11, 6, 1, 0,
      10, 1, 6, 11, 0, 9, 2, 11, 9, 5, 2, 9, 11, 2, 7
  };

  meshData.vertices.resize(12);
  meshData.indices.assign(&k[0], &k[60]);

  for (size_t i              = 0; i < 12; ++i)
    meshData.vertices[i].pos = pos[i];

  for (int32 i = 0; i < numSubdivisions; ++i)
    subdivide(meshData);

  for (size_t i = 0; i < meshData.vertices.size(); ++i)
  {
    meshData.vertices[i].normal = meshData.vertices[i].pos.normalize();
    meshData.vertices[i].pos    = meshData.vertices[i].normal * radius;

    float theta = std::atan2(meshData.vertices[i].pos.z(), meshData.vertices[i].pos.x());

    if (theta < 0.0f)
      theta += math::c_pi * 2.0f;

    float phi = std::acos(meshData.vertices[i].pos.y() / radius);

    meshData.vertices[i].texUV.x() = theta / (math::c_pi * 2.0f);
    meshData.vertices[i].texUV.y() = phi / math::c_pi;

    meshData.vertices[i].tangent.x() = -radius * std::sin(phi) * std::sin(theta);
    meshData.vertices[i].tangent.y() = 0.0f;
    meshData.vertices[i].tangent.z() = +radius * std::sin(phi) * std::cos(theta);
    meshData.vertices[i].tangent     = meshData.vertices[i].tangent.normalize();
  }

  auto fixSeams = [](core::SMeshRawData& m)
  {
    for (size_t t = 0; t + 2 < m.indices.size(); t += 3)
    {
      uint32 i0 = static_cast<uint32>(m.indices[t + 0]);
      uint32 i1 = static_cast<uint32>(m.indices[t + 1]);
      uint32 i2 = static_cast<uint32>(m.indices[t + 2]);

      float u0 = m.vertices[i0].texUV.x();
      float u1 = m.vertices[i1].texUV.x();
      float u2 = m.vertices[i2].texUV.x();

      if (std::abs(u0 - u1) > 0.5f)
        (u0 < u1) ? u0 += 1.0f : u1 += 1.0f;
      if (std::abs(u1 - u2) > 0.5f)
        (u1 < u2) ? u1 += 1.0f : u2 += 1.0f;
      if (std::abs(u0 - u2) > 0.5f)
        (u0 < u2) ? u0 += 1.0f : u2 += 1.0f;

      m.vertices[i0].texUV.x() = u0;
      m.vertices[i1].texUV.x() = u1;
      m.vertices[i2].texUV.x() = u2;
    }
    for (auto& v : m.vertices)
      v.texUV.x() -= std::floor(v.texUV.x());
  };

  fixSeams(meshData);
  return meshData;
}

core::SMeshRawData asset::createCylinderGeometry(
    float bottomRadius,
    float topRadius,
    float height,
    int32 sliceCount,
    int32 stackCount)
{
  core::SMeshRawData meshData;

  float stackHeight = height / static_cast<float>(stackCount);
  float radiusStep  = (topRadius - bottomRadius) / static_cast<float>(stackCount);

  int32 ringCount = stackCount + 1;

  for (int32 i = 0; i < ringCount; ++i)
  {
    float y = -0.5f * height + static_cast<float>(i) * stackHeight;
    float r = bottomRadius + static_cast<float>(i) * radiusStep;

    float dTheta = 2.0f * math::c_pi / static_cast<float>(sliceCount);
    for (int32 j = 0; j <= sliceCount; ++j)
    {
      core::SVertex vertex;

      float float_j = static_cast<float>(j);
      float c       = std::cos(float_j * dTheta);
      float s       = std::sin(float_j * dTheta);

      vertex.pos = Vec3(r * c, y, r * s);

      vertex.texUV.x() = float_j / static_cast<float>(sliceCount);
      vertex.texUV.y() = 1.0f - static_cast<float>(i) / static_cast<float>(stackCount);

      vertex.tangent = Vec3(-s, 0.0f, c);

      float dr = bottomRadius - topRadius;
      Vec3 bitangent(dr * c, -height, dr * s);

      vertex.normal = vertex.tangent.cross(bitangent).normalize();
      meshData.vertices.push_back(vertex);
    }
  }

  int32 ringSVertexCount = sliceCount + 1;

  for (int32 i = 0; i < stackCount; ++i)
  {
    for (int32 j = 0; j < sliceCount; ++j)
    {
      meshData.indices.push_back(static_cast<uint32>(i * ringSVertexCount + j));
      meshData.indices.push_back(static_cast<uint32>((i + 1) * ringSVertexCount + j));
      meshData.indices.push_back(static_cast<uint32>((i + 1) * ringSVertexCount + j + 1));

      meshData.indices.push_back(static_cast<uint32>(i * ringSVertexCount + j));
      meshData.indices.push_back(static_cast<uint32>((i + 1) * ringSVertexCount + j + 1));
      meshData.indices.push_back(static_cast<uint32>(i * ringSVertexCount + j + 1));
    }
  }

  buildCylinderTopCap(topRadius, height, sliceCount, meshData);
  buildCylinderBottomCap(bottomRadius, height, sliceCount, meshData);

  return meshData;
}

core::SMeshRawData asset::createGridGeometry(float width, float depth, int32 m, int32 n)
{
  assert(m >= 2 && n >= 2);
  core::SMeshRawData meshData;

  int32 vertexCount = m * n;
  int32 faceCount   = (m - 1) * (n - 1) * 2;

  float halfWidth = 0.5f * width;
  float halfDepth = 0.5f * depth;

  float dx = width / static_cast<float>(n - 1);
  float dz = depth / static_cast<float>(m - 1);

  float du = 1.0f / static_cast<float>(n - 1);
  float dv = 1.0f / static_cast<float>(m - 1);

  meshData.vertices.resize(static_cast<size_t>(vertexCount));
  for (int32 i = 0; i < m; ++i)
  {
    float z = halfDepth - static_cast<float>(i) * dz;
    for (int32 j = 0; j < n; ++j)
    {
      float x = -halfWidth + static_cast<float>(j) * dx;

      size_t index                     = static_cast<size_t>(i * n + j);
      meshData.vertices[index].pos     = Vec3(x, 0.0f, z);
      meshData.vertices[index].normal  = Vec3(0.0f, 1.0f, 0.0f);
      meshData.vertices[index].tangent = Vec3(1.0f, 0.0f, 0.0f);

      meshData.vertices[index].texUV.x() = static_cast<float>(j) * du;
      meshData.vertices[index].texUV.y() = static_cast<float>(i) * dv;
    }
  }

  meshData.indices.resize(static_cast<size_t>(faceCount * 3));

  int32 k = 0;
  for (int32 i = 0; i < m - 1; ++i)
  {
    for (int32 j = 0; j < n - 1; ++j)
    {
      size_t index_k                = static_cast<size_t>(k);
      meshData.indices[index_k]     = static_cast<uint32>(i * n + j);
      meshData.indices[index_k + 1] = static_cast<uint32>(i * n + j + 1);
      meshData.indices[index_k + 2] = static_cast<uint32>((i + 1) * n + j);

      meshData.indices[index_k + 3] = static_cast<uint32>((i + 1) * n + j);
      meshData.indices[index_k + 4] = static_cast<uint32>(i * n + j + 1);
      meshData.indices[index_k + 5] = static_cast<uint32>((i + 1) * n + j + 1);

      k += 6;
    }
  }

  return meshData;
}