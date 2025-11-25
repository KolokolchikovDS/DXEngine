export module Engine.Runtime.Assets.MeshManager:PrimitiveGenerator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import <algorithm>;
import <cassert>;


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
    // Save a copy of the input geometry.
    core::SMeshRawData inputCopy = meshData;
    
    meshData.vertices.resize(0);
    meshData.indices.resize(0);

    //       v1
    //       *
    //      / \
    //     /   \
    //  m0*-----*m1
    //   / \   / \
    //  /   \ /   \
    // *-----*-----*
    // v0    m2     v2

    int32 numTris = static_cast<int32>(inputCopy.indices.size()) / 3;
    for (int32 i = 0; i < numTris; ++i)
    {
      core::SVertex v0 = inputCopy.vertices[inputCopy.indices[i * 3 + 0]];
      core::SVertex v1 = inputCopy.vertices[inputCopy.indices[i * 3 + 1]];
      core::SVertex v2 = inputCopy.vertices[inputCopy.indices[i * 3 + 2]];

      //
      // Generate the midpoints.
      //

      core::SVertex m0 = midPoint(v0, v1);
      core::SVertex m1 = midPoint(v1, v2);
      core::SVertex m2 = midPoint(v0, v2);

      //
      // Add new geometry.
      //

      meshData.vertices.push_back(v0); // 0
      meshData.vertices.push_back(v1); // 1
      meshData.vertices.push_back(v2); // 2
      meshData.vertices.push_back(m0); // 3
      meshData.vertices.push_back(m1); // 4
      meshData.vertices.push_back(m2); // 5

      meshData.indices.push_back(i * 6 + 0);
      meshData.indices.push_back(i * 6 + 3);
      meshData.indices.push_back(i * 6 + 5);

      meshData.indices.push_back(i * 6 + 3);
      meshData.indices.push_back(i * 6 + 4);
      meshData.indices.push_back(i * 6 + 5);

      meshData.indices.push_back(i * 6 + 5);
      meshData.indices.push_back(i * 6 + 4);
      meshData.indices.push_back(i * 6 + 2);

      meshData.indices.push_back(i * 6 + 3);
      meshData.indices.push_back(i * 6 + 1);
      meshData.indices.push_back(i * 6 + 4);
    }
  }

  void buildCylinderTopCap(
      float topRadius,
      float height,
      int32 sliceCount,
      core::SMeshRawData& meshData)
  {
    int32 baseIndex = (int32)meshData.vertices.size();

    float y      = 0.5f * height;
    float dTheta = 2.0f * math::c_pi / sliceCount;

    // Duplicate cap ring vertices because the texture coordinates and normals differ.
    for (int32 i = 0; i <= sliceCount; ++i)
    {
      float x = topRadius * cosf(i * dTheta);
      float z = topRadius * sinf(i * dTheta);

      // Scale down by the height to try and make top cap texture coord area
      // proportional to base.
      float denom = std::max(topRadius, 1e-6f);
      float u     = x / (2.0f * denom) + 0.5f;
      float v     = z / (2.0f * denom) + 0.5f;

      meshData.vertices.push_back(core::SVertex(x, y, z, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, u, v));
    }

    // Cap center vertex.
    meshData.vertices.push_back(core::SVertex(0.0f, y, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.5f, 0.5f));

    // Index of center vertex.
    int32 centerIndex = (int32)meshData.vertices.size() - 1;

    for (int32 i = 0; i < sliceCount; ++i)
    {
      meshData.indices.push_back(centerIndex);
      meshData.indices.push_back(baseIndex + i + 1);
      meshData.indices.push_back(baseIndex + i);
    }
  }

  void buildCylinderBottomCap(
      float bottomRadius,
      float height,
      int32 sliceCount,
      core::SMeshRawData& meshData)
  {
    int32 baseIndex = (int32)meshData.vertices.size();
    float y         = -0.5f * height;

    // vertices of ring
    float dTheta = 2.0f * math::c_pi / sliceCount;
    for (int32 i = 0; i <= sliceCount; ++i)
    {
      float x = bottomRadius * cosf(i * dTheta);
      float z = bottomRadius * sinf(i * dTheta);

      // Scale down by the height to try and make top cap texture coord area
      // proportional to base.
      float u = x / height + 0.5f;
      float v = z / height + 0.5f;

      meshData.vertices.push_back(core::SVertex(x, y, z, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, u, v));
    }

    // Cap center vertex.
    meshData.vertices.push_back(core::SVertex(0.0f, y, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.5f, 0.5f));

    // Cache the index of center vertex.
    int32 centerIndex = (int32)meshData.vertices.size() - 1;

    for (int32 i = 0; i < sliceCount; ++i)
    {
      meshData.indices.push_back(centerIndex);
      meshData.indices.push_back(baseIndex + i);
      meshData.indices.push_back(baseIndex + i + 1);
    }
  }
}

core::SMeshRawData asset::createBoxGeometry(float width, float height, float depth, int32 numSubdivisions)
{
  assert(numSubdivisions >=2 && numSubdivisions <=6);

  core::SMeshRawData meshData;
  meshData.vertices.reserve(24);

  core::SVertex v[24];

  float w2 = 0.5f * width;
  float h2 = 0.5f * height;
  float d2 = 0.5f * depth;

  // Fill in the front face vertex data.
  v[0] = core::SVertex(-w2, -h2, -d2, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  v[1] = core::SVertex(-w2, +h2, -d2, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  v[2] = core::SVertex(+w2, +h2, -d2, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f);
  v[3] = core::SVertex(+w2, -h2, -d2, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f);

  // Fill in the back face vertex data.
  v[4] = core::SVertex(-w2, -h2, +d2, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f);
  v[5] = core::SVertex(+w2, -h2, +d2, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  v[6] = core::SVertex(+w2, +h2, +d2, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  v[7] = core::SVertex(-w2, +h2, +d2, 0.0f, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f);

  // Fill in the top face vertex data.
  v[8]  = core::SVertex(-w2, +h2, -d2, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  v[9]  = core::SVertex(-w2, +h2, +d2, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  v[10] = core::SVertex(+w2, +h2, +d2, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f);
  v[11] = core::SVertex(+w2, +h2, -d2, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f);

  // Fill in the bottom face vertex data.
  v[12] = core::SVertex(-w2, -h2, -d2, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f);
  v[13] = core::SVertex(+w2, -h2, -d2, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  v[14] = core::SVertex(+w2, -h2, +d2, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  v[15] = core::SVertex(-w2, -h2, +d2, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f);

  // Fill in the left face vertex data.
  v[16] = core::SVertex(-w2, -h2, +d2, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f);
  v[17] = core::SVertex(-w2, +h2, +d2, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);
  v[18] = core::SVertex(-w2, +h2, -d2, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f);
  v[19] = core::SVertex(-w2, -h2, -d2, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f, 1.0f);

  // Fill in the right face vertex data.
  v[20] = core::SVertex(+w2, -h2, -d2, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f);
  v[21] = core::SVertex(+w2, +h2, -d2, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
  v[22] = core::SVertex(+w2, +h2, +d2, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
  v[23] = core::SVertex(+w2, -h2, +d2, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);

  meshData.vertices.assign(&v[0], &v[24]);

  //
  // Create the indices.
  //
  meshData.indices.reserve(36);
  int32 i[36];

  // Fill in the front face index data
  i[0] = 0;
  i[1] = 1;
  i[2] = 2;
  i[3] = 0;
  i[4] = 2;
  i[5] = 3;

  // Fill in the back face index data
  i[6]  = 4;
  i[7]  = 5;
  i[8]  = 6;
  i[9]  = 4;
  i[10] = 6;
  i[11] = 7;

  // Fill in the top face index data
  i[12] = 8;
  i[13] = 9;
  i[14] = 10;
  i[15] = 8;
  i[16] = 10;
  i[17] = 11;

  // Fill in the bottom face index data
  i[18] = 12;
  i[19] = 13;
  i[20] = 14;
  i[21] = 12;
  i[22] = 14;
  i[23] = 15;

  // Fill in the left face index data
  i[24] = 16;
  i[25] = 17;
  i[26] = 18;
  i[27] = 16;
  i[28] = 18;
  i[29] = 19;

  // Fill in the right face index data
  i[30] = 20;
  i[31] = 21;
  i[32] = 22;
  i[33] = 20;
  i[34] = 22;
  i[35] = 23;

  meshData.indices.assign(&i[0], &i[36]);

  // Put a cap on the number of subdivisions.
  numSubdivisions = std::min<int32>(numSubdivisions, 6);

  for (int32 idx = 0; idx < numSubdivisions; ++idx)
    subdivide(meshData);

  return meshData;
}

core::SMeshRawData asset::createSphereGeometry(float radius, int32 sliceCount, int32 stackCount)
{
  core::SMeshRawData meshData;
  meshData.vertices.reserve(2 + (stackCount - 1) * (sliceCount + 1));
  meshData.indices.reserve(6 * (stackCount - 1) * sliceCount);

  core::SVertex topSVertex(0.0f, +radius, 0.0f, 0.0f, +1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  core::SVertex bottomSVertex(0.0f, -radius, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);

  meshData.vertices.push_back(topSVertex);

  float phiStep   = math::c_pi / stackCount;
  float thetaStep = 2.0f * math::c_pi / sliceCount;

  // Compute vertices for each stack ring (do not count the poles as rings).
  for (int32 i = 1; i <= stackCount - 1; ++i)
  {
    float phi = i * phiStep;

    // vertices of ring.
    for (int32 j = 0; j <= sliceCount; ++j)
    {
      float theta = j * thetaStep;

      core::SVertex v;

      // spherical to cartesian
      v.pos.x() = radius * sinf(phi) * cosf(theta);
      v.pos.y() = radius * cosf(phi);
      v.pos.z() = radius * sinf(phi) * sinf(theta);

      // Partial derivative of P with respect to theta
      v.tangent.x() = -radius * sinf(phi) * sinf(theta);
      v.tangent.y() = 0.0f;
      v.tangent.z() = +radius * sinf(phi) * cosf(theta);
      v.tangent   = v.tangent.normalize();

      v.normal  = v.pos.normalize();
      v.texUV.x() = theta / (math::c_pi * 2);
      v.texUV.y() = phi / math::c_pi;

      meshData.vertices.push_back(v);
    }
  }

  meshData.vertices.push_back(bottomSVertex);

  for (int32 i = 1; i <= sliceCount; ++i)
  {
    meshData.indices.push_back(0);
    meshData.indices.push_back(i + 1);
    meshData.indices.push_back(i);
  }

  int32 baseIndex        = 1;
  int32 ringSVertexCount = sliceCount + 1;
  for (int32 i = 0; i < stackCount - 2; ++i)
  {
    for (int32 j = 0; j < sliceCount; ++j)
    {
      meshData.indices.push_back(baseIndex + i * ringSVertexCount + j);
      meshData.indices.push_back(baseIndex + i * ringSVertexCount + j + 1);
      meshData.indices.push_back(baseIndex + (i + 1) * ringSVertexCount + j);

      meshData.indices.push_back(baseIndex + (i + 1) * ringSVertexCount + j);
      meshData.indices.push_back(baseIndex + i * ringSVertexCount + j + 1);
      meshData.indices.push_back(baseIndex + (i + 1) * ringSVertexCount + j + 1);
    }
  }

  int32 southPoleIndex = (int32)meshData.vertices.size() - 1;

  baseIndex = southPoleIndex - ringSVertexCount;

  for (int32 i = 0; i < sliceCount; ++i)
  {
    meshData.indices.push_back(southPoleIndex);
    meshData.indices.push_back(baseIndex + i);
    meshData.indices.push_back(baseIndex + i + 1);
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

  int32 k[60] =
  {
      1, 4, 0, 4, 9, 0, 4, 5, 9, 8, 5, 4, 1, 8, 4,
      1, 10, 8, 10, 3, 8, 8, 3, 5, 3, 2, 5, 3, 7, 2,
      3, 10, 7, 10, 6, 7, 6, 11, 7, 6, 0, 11, 6, 1, 0,
      10, 1, 6, 11, 0, 9, 2, 11, 9, 5, 2, 9, 11, 2, 7
  };

  meshData.vertices.resize(12);
  meshData.indices.assign(&k[0], &k[60]);

  for (int32 i               = 0; i < 12; ++i)
    meshData.vertices[i].pos = pos[i];

  for (int32 i = 0; i < numSubdivisions; ++i)
    subdivide(meshData);

  // Project vertices onto sphere and scale.
  for (int32 i = 0; i < meshData.vertices.size(); ++i)
  {
    // Project onto unit sphere.
    meshData.vertices[i].normal = meshData.vertices[i].pos.normalize();

    // Project onto sphere.
    meshData.vertices[i].pos = meshData.vertices[i].normal * radius;

    // Derive texture coordinates from spherical coordinates.
    float theta = atan2f(meshData.vertices[i].pos.z(), meshData.vertices[i].pos.x());

    // Put in [0, 2pi].
    if (theta < 0.0f)
      theta += math::c_pi * 2.0f;

    float phi = acosf(meshData.vertices[i].pos.y() / radius);

    meshData.vertices[i].texUV.x() = theta / (math::c_pi * 2.0f);
    meshData.vertices[i].texUV.y() = phi / math::c_pi;

    // Partial derivative of P with respect to theta
    meshData.vertices[i].tangent.x() = -radius * sinf(phi) * sinf(theta);
    meshData.vertices[i].tangent.y() = 0.0f;
    meshData.vertices[i].tangent.z() = +radius * sinf(phi) * cosf(theta);
    meshData.vertices[i].tangent   = meshData.vertices[i].tangent.normalize();
  }

  auto fixSeams = [](core::SMeshRawData& m)
  {
    for (size_t t = 0; t + 2 < m.indices.size(); t += 3)
    {
      uint32 i0 = m.indices[t + 0], i1 = m.indices[t + 1], i2 = m.indices[t + 2];
      float u0  = m.vertices[i0].texUV.x();
      float u1  = m.vertices[i1].texUV.x();
      float u2  = m.vertices[i2].texUV.x();

      if (fabsf(u0 - u1) > 0.5f)
        (u0 < u1) ? u0 += 1.f : u1 += 1.f;
      if (fabsf(u1 - u2) > 0.5f)
        (u1 < u2) ? u1 += 1.f : u2 += 1.f;
      if (fabsf(u0 - u2) > 0.5f)
        (u0 < u2) ? u0 += 1.f : u2 += 1.f;

      m.vertices[i0].texUV.x() = u0;
      m.vertices[i1].texUV.x() = u1;
      m.vertices[i2].texUV.x() = u2;
    }
    for (auto& v : m.vertices)
      v.texUV.x() -= floorf(v.texUV.x());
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

  //
  // Build Stacks.
  // 

  float stackHeight = height / stackCount;

  // Amount to increment radius as we move up each stack level from bottom to top.
  float radiusStep = (topRadius - bottomRadius) / stackCount;

  int32 ringCount = stackCount + 1;

  // Compute vertices for each stack ring starting at the bottom and moving up.
  for (int32 i = 0; i < ringCount; ++i)
  {
    float y = -0.5f * height + i * stackHeight;
    float r = bottomRadius + i * radiusStep;

    // vertices of ring
    float dTheta = 2.0f * math::c_pi / sliceCount;
    for (int32 j = 0; j <= sliceCount; ++j)
    {
      core::SVertex vertex;

      float c = cosf(j * dTheta);
      float s = sinf(j * dTheta);

      vertex.pos = Vec3(r * c, y, r * s);

      vertex.texUV.x() = (float)j / sliceCount;
      vertex.texUV.y() = 1.0f - (float)i / stackCount;

      vertex.tangent = Vec3(-s, 0.0f, c);

      float dr = bottomRadius - topRadius;
      Vec3 bitangent(dr * c, -height, dr * s);

      vertex.normal = vertex.tangent.cross(bitangent).normalize();
      meshData.vertices.push_back(vertex);
    }
  }

  int32 ringSVertexCount = sliceCount + 1;

  // Compute indices for each stack.
  for (int32 i = 0; i < stackCount; ++i)
  {
    for (int32 j = 0; j < sliceCount; ++j)
    {
      meshData.indices.push_back(i * ringSVertexCount + j);
      meshData.indices.push_back((i + 1) * ringSVertexCount + j);
      meshData.indices.push_back((i + 1) * ringSVertexCount + j + 1);

      meshData.indices.push_back(i * ringSVertexCount + j);
      meshData.indices.push_back((i + 1) * ringSVertexCount + j + 1);
      meshData.indices.push_back(i * ringSVertexCount + j + 1);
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

  //
  // Create the vertices.
  //

  float halfWidth = 0.5f * width;
  float halfDepth = 0.5f * depth;

  float dx = width / (n - 1);
  float dz = depth / (m - 1);

  float du = 1.0f / (n - 1);
  float dv = 1.0f / (m - 1);

  meshData.vertices.resize(vertexCount);
  for (int32 i = 0; i < m; ++i)
  {
    float z = halfDepth - i * dz;
    for (int32 j = 0; j < n; ++j)
    {
      float x = -halfWidth + j * dx;

      meshData.vertices[i * n + j].pos     = Vec3(x, 0.0f, z);
      meshData.vertices[i * n + j].normal  = Vec3(0.0f, 1.0f, 0.0f);
      meshData.vertices[i * n + j].tangent = Vec3(1.0f, 0.0f, 0.0f);

      // Stretch texture over grid.
      meshData.vertices[i * n + j].texUV.x() = j * du;
      meshData.vertices[i * n + j].texUV.y() = i * dv;
    }
  }

  //
  // Create the indices.
  //

  meshData.indices.resize(faceCount * 3); // 3 indices per face

  // Iterate over each quad and compute indices.
  int32 k = 0;
  for (int32 i = 0; i < m - 1; ++i)
  {
    for (int32 j = 0; j < n - 1; ++j)
    {
      meshData.indices[k]     = i * n + j;
      meshData.indices[k + 1] = i * n + j + 1;
      meshData.indices[k + 2] = (i + 1) * n + j;

      meshData.indices[k + 3] = (i + 1) * n + j;
      meshData.indices[k + 4] = i * n + j + 1;
      meshData.indices[k + 5] = (i + 1) * n + j + 1;

      k += 6; // next quad
    }
  }

  return meshData;
}
