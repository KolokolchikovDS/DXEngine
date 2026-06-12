module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/GraphicConfig.h>
#include <Core/CheckMacros.h>
module Engine.Graphics.RenderResourceManager;

constexpr size_t c_glyphVerticesCapacity   = 2048;
constexpr size_t c_glyphPrimitivesCapacity = 1024;
constexpr size_t c_glyphsCapacity          = 256;
constexpr size_t c_textRenderQueueCapacity = 1024;

constexpr size_t c_verticesCapacity         = 64 * 1024;
constexpr size_t c_meshletsCapacity         = 16 * 1024;
constexpr size_t c_meshletTrianglesCapacity = 48 * 1024;
constexpr size_t c_lodsCapacity             = 1024;

constexpr size_t c_initialDebugLinesCapacity = 1024;
constexpr size_t c_initialInstanceCapacity   = 1000 * 1024;


namespace
{
  void tryEmplaceBuffer(FHashFlatMap<gfx::EBufferInstance, gfx::CBuffer>& buffers, gfx::EBufferInstance key, gfx::CBuffer buffer)
  {
    auto [_, result] = buffers.try_emplace(key, std::move(buffer));
    CHECK_MSG(result, "The key has already been added")
  }

  void tryEmplaceTexture(FHashFlatMap<gfx::EBufferInstance, gfx::CTexture>& textures, gfx::EBufferInstance key, gfx::CTexture texture)
  {
    auto [_, result] = textures.try_emplace(key, std::move(texture));
    CHECK_MSG(result, "Texture key has already been added")
  }
}

gfx::CRenderResourceManager::CRenderResourceManager(nvrhi::IDevice* pDevice)
  : m_device{pDevice},
    m_samplers{m_device}
{
  m_instancedBatchesLocal.reserve(512);

  auto bufferInserter = [this](gfx::EBufferInstance key, gfx::CBuffer buffer) { tryEmplaceBuffer(m_buffers, key, std::move(buffer)); };

  // Persistent Buffers
  bufferInserter(
      EBufferInstance::GlyphVertices,
      CBuffer{m_device, EBufferType::StructuredSrv, "Glyph Vertices ", c_glyphVerticesCapacity, sizeof(core::GlyphVertexType), 1});

  bufferInserter(
      EBufferInstance::GlyphTriangles,
      CBuffer{m_device, EBufferType::StructuredSrv, "Glyph Triangles ", c_glyphPrimitivesCapacity, sizeof(core::GlyphTriangleType), 1});

  bufferInserter(
      EBufferInstance::GlyphPrimitives,
      CBuffer{m_device, EBufferType::StructuredSrv, "Glyph Primitives ", c_glyphPrimitivesCapacity, sizeof(core::EGlyphPrimitiveType), 1});

  bufferInserter(
      EBufferInstance::GlyphRenderItems,
      CBuffer{m_device, EBufferType::StructuredSrv, "Glyph Render Items ", c_glyphsCapacity, sizeof(core::GlyphRenderItem), 1});

  bufferInserter(
      EBufferInstance::MeshletVertexPositions,
      CBuffer{m_device, EBufferType::RawSrv, "Vertex Positions ", c_verticesCapacity, sizeof(VertexPosition), 1});

  bufferInserter(
      EBufferInstance::MeshletVertexAttributes,
      CBuffer{m_device, EBufferType::RawSrv, "Vertex Attributes ", c_verticesCapacity, sizeof(VertexAttribute), 1});

  bufferInserter(
      EBufferInstance::Meshlets,
      CBuffer{m_device, EBufferType::StructuredSrv, "Meshlets ", c_meshletsCapacity, sizeof(Meshlet), 1});

  bufferInserter(
      EBufferInstance::MeshletBounds,
      CBuffer{m_device, EBufferType::StructuredSrv, "Meshlet Bounds", c_meshletsCapacity, sizeof(MeshletBounds), 1});

  bufferInserter(
      EBufferInstance::MeshletTriangles,
      CBuffer{m_device, EBufferType::StructuredSrv, "Meshlet Triangles", c_meshletTrianglesCapacity, sizeof(uint32), 1});

  bufferInserter(
      EBufferInstance::MeshletLods,
      CBuffer{m_device, EBufferType::StructuredSrv, "Meshlet LODs", c_meshletTrianglesCapacity, sizeof(MeshLod), 1});

  bufferInserter(
      EBufferInstance::TextRenderQueue,
      CBuffer{m_device, EBufferType::StructuredSrv, "Text Render Queue ", c_textRenderQueueCapacity, sizeof(core::CharacterRenderPayload),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::DebugLinesRenderQueue,
      CBuffer{m_device, EBufferType::StructuredSrv, "Debug Lines Render Queue ", c_initialDebugLinesCapacity, sizeof(DebugLineRenderItem),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::InstancesData,
      CBuffer{m_device, EBufferType::StructuredSrv, "Instance Data ", c_initialInstanceCapacity, sizeof(InstanceData),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::InstancesBatches,
      CBuffer{m_device, EBufferType::StructuredSrv, "Instanced Batches ", c_initialInstanceCapacity, sizeof(InstancedBatch),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::FrameData,
      CBuffer{m_device, EBufferType::Constant, "Frame Data ", c_initialInstanceCapacity, sizeof(FrameData),
              core::c_numFlyFrames});

  // Transient Buffers
  bufferInserter(
      EBufferInstance::FrameCounts,
      CBuffer{m_device, EBufferType::RawUav, "Frame Counts ", 1, FRAME_COUNTERS_BUFFER_SIZE,
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::MeshletCandidates,
      CBuffer{m_device, EBufferType::StructuredUav, "Meshlet Candidates ", MAX_VISIBLE_MESHLETS, sizeof(MeshletCandidate),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::VisibleMeshlets,
      CBuffer{m_device, EBufferType::StructuredUav, "Visible Meshlets ", MAX_VISIBLE_MESHLETS, sizeof(MeshletRenderItem),
              core::c_numFlyFrames});
}

void gfx::CRenderResourceManager::updateResources(const core::SceneRenderInfo& renderInfo, const nvrhi::FramebufferInfoEx& fbInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

  auto& instanceData     = m_buffers.at(EBufferInstance::InstancesData);
  auto& textRenderQueue  = m_buffers.at(EBufferInstance::TextRenderQueue);
  auto& debugLines       = m_buffers.at(EBufferInstance::DebugLinesRenderQueue);
  auto& frameDataBuff    = m_buffers.at(EBufferInstance::FrameData);
  auto& instancedBatches = m_buffers.at(EBufferInstance::InstancesBatches);

  auto cmdList = m_device->createCommandList();
  cmdList->open();
  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

    instanceData.updateData(cmdList, m_frameIndex, renderInfo.instanceData.data(), renderInfo.instanceData.size());
    textRenderQueue.updateData(cmdList, m_frameIndex, renderInfo.characters.data(), renderInfo.characters.size());
    debugLines.updateData(cmdList, m_frameIndex, renderInfo.debugLines.data(), renderInfo.debugLines.size());

    const auto& frameData = FrameData{.camera = renderInfo.camera,
                                      .resolution = Vec2{static_cast<float>(fbInfo.width), static_cast<float>(fbInfo.height)}};
    frameDataBuff.updateData(cmdList, m_frameIndex, &frameData, 1);

    updateLocalInstancedBatches(renderInfo);
    instancedBatches.updateData(cmdList, m_frameIndex, m_instancedBatchesLocal.data(), m_instancedBatchesLocal.size());
  }

  cmdList->close();
  m_device->executeCommandList(cmdList);
}

void gfx::CRenderResourceManager::allocateFont(core::GpuFontData font)
{
  auto& glyphVertexBuffer   = m_buffers.at(EBufferInstance::GlyphVertices);
  auto& glyphTriangleBuffer = m_buffers.at(EBufferInstance::GlyphTriangles);
  auto& glyphPrimitives     = m_buffers.at(EBufferInstance::GlyphPrimitives);
  auto& renderItems         = m_buffers.at(EBufferInstance::GlyphRenderItems);

  const auto verticesBase  = static_cast<uint32>(glyphVertexBuffer.count());
  const auto trianglesBase = static_cast<uint32>(glyphTriangleBuffer.count());

  auto cmdList = m_device->createCommandList();
  cmdList->open();
  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

    glyphVertexBuffer.appendData(cmdList, font.vertices.data(), font.vertices.size());
    glyphTriangleBuffer.appendData(cmdList, font.triangles.data(), font.triangles.size());
    glyphPrimitives.appendData(cmdList, font.primitiveTypes.data(), font.primitiveTypes.size());

    for (auto& glyph : font.glyphRenderItems)
    {
      glyph.vertexBaseIndex   = verticesBase + glyph.vertexBaseIndex;
      glyph.triangleBaseIndex = trianglesBase + glyph.triangleBaseIndex;
    }
    renderItems.appendData(cmdList, font.glyphRenderItems.data(), font.glyphRenderItems.size());
  }

  cmdList->close();
  m_device->executeCommandList(cmdList);
}

core::CGpuMeshId gfx::CRenderResourceManager::allocateMesh(core::MeshletGeometry meshletGeo)
{
  auto& vertexPositions  = m_buffers.at(EBufferInstance::MeshletVertexPositions);
  auto& vertexAttributes = m_buffers.at(EBufferInstance::MeshletVertexAttributes);
  auto& triangles        = m_buffers.at(EBufferInstance::MeshletTriangles);
  auto& meshlets         = m_buffers.at(EBufferInstance::Meshlets);
  auto& meshletBounds    = m_buffers.at(EBufferInstance::MeshletBounds);
  auto& lods             = m_buffers.at(EBufferInstance::MeshletLods);

  const auto globalVertexBase           = static_cast<uint32>(vertexPositions.count());
  const auto globalMeshletTrianglesBase = static_cast<uint32>(triangles.count());
  const auto globalMeshletBase          = static_cast<uint32>(meshlets.count());
  const auto globalLodsBase             = static_cast<uint32>(lods.count());

  for (auto& meshlet : meshletGeo.meshlets)
  {
    meshlet.vertexOffset += globalVertexBase;
    meshlet.triangleOffset += globalMeshletTrianglesBase;
  }

  for (auto& lod : meshletGeo.lods)
    lod.meshletOffset += globalMeshletBase;

  auto cmdList = m_device->createCommandList();
  cmdList->open();

  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

    vertexPositions.appendData(cmdList, meshletGeo.vertexPos.data(), meshletGeo.vertexPos.size());
    vertexAttributes.appendData(cmdList, meshletGeo.vertexAttrs.data(), meshletGeo.vertexAttrs.size());
    triangles.appendData(cmdList, meshletGeo.meshletTriangleIndices.data(), meshletGeo.meshletTriangleIndices.size());
    meshlets.appendData(cmdList, meshletGeo.meshlets.data(), meshletGeo.meshlets.size());
    meshletBounds.appendData(cmdList, meshletGeo.meshletBounds.data(), meshletGeo.meshletBounds.size());
    lods.appendData(cmdList, meshletGeo.lods.data(), meshletGeo.lods.size());
  }

  cmdList->close();
  m_device->executeCommandList(cmdList);

  MeshRenderItem res;
  res.lodBufferOffset   = globalLodsBase;
  res.lodsCount         = static_cast<uint32>(meshletGeo.lods.size());
  res.lod0MeshletsCount = meshletGeo.lods.empty() ? 0 : meshletGeo.lods[0].meshletCount;
  res.meshBounds        = meshletGeo.meshBounds;

  auto key = core::CGpuMeshId{};
  m_meshletRenderItems.emplace(key, std::move(res));
  return key;
}

nvrhi::BufferHandle gfx::CRenderResourceManager::getBuffer(EBufferInstance resource) const
{
  if (auto it = m_buffers.find(resource); it != m_buffers.end())
  {
    const auto& [_, buffer] = *it;
    const auto index        = buffer.buffersCount() == 1 ? 0 : m_frameIndex;
    return buffer.handle(index);
  }
  BROKEN_INVARIANT("GpuBuffer not found")
}

nvrhi::TextureHandle gfx::CRenderResourceManager::getTexture(EBufferInstance) const
{
  return nvrhi::TextureHandle{};
}

nvrhi::SamplerHandle gfx::CRenderResourceManager::getSampler(ESampler sampler) const
{
  return m_samplers.handle(sampler);
}

const gfx::MeshRenderItem& gfx::CRenderResourceManager::meshletRenderItem(core::CGpuMeshId id) const
{
  if (auto it = m_meshletRenderItems.find(id); it != m_meshletRenderItems.end())
    return it->second;
  BROKEN_INVARIANT("Mesh id not found");
}

void gfx::CRenderResourceManager::updateLocalInstancedBatches(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  m_instancedBatchesLocal.clear();

  for (const auto& batch : renderInfo.batches)
  {
    const auto renderItem = meshletRenderItem(batch.meshId);
    if (renderItem.lod0MeshletsCount == 0)
      continue;

    InstancedBatch payload;
    payload.lodsOffset      = renderItem.lodBufferOffset;
    payload.lodsCount       = renderItem.lodsCount;
    payload.instanceOffset  = batch.firstInstance;
    payload.instanceCount   = batch.instanceCount;
    payload.meshBounds      = renderItem.meshBounds;
    payload.maxMeshletCount = renderItem.lod0MeshletsCount;
    m_instancedBatchesLocal.push_back(std::move(payload));
  }
}