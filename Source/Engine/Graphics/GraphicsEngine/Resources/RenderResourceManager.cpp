module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/GraphicConfig.h>
#include <Core/CheckMacros.h>
module Engine.Graphics.RenderResourceManager;


namespace
{
  void tryEmplaceTexture(FHashFlatMap<gfx::EBufferInstance, gfx::CTexture>& textures, gfx::EBufferInstance key, gfx::CTexture texture)
  {
    auto [_, result] = textures.try_emplace(key, std::move(texture));
    CHECK_MSG(result, "Texture key has already been added")
  }
}

gfx::CRenderResourceManager::CRenderResourceManager(nvrhi::DeviceHandle pDevice)
  : m_device{pDevice},
    m_bufferManager{m_device},
    m_samplers{m_device}
{
  m_instancedBatchesLocal.reserve(512);
}

void gfx::CRenderResourceManager::updateResources(const core::SceneRenderInfo& renderInfo, const nvrhi::FramebufferInfoEx& fbInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

  auto& instanceData     = m_bufferManager.buffer(EBufferInstance::InstancesData);
  auto& textRenderQueue  = m_bufferManager.buffer(EBufferInstance::TextRenderQueue);
  auto& debugLines       = m_bufferManager.buffer(EBufferInstance::DebugLinesRenderQueue);
  auto& frameDataBuff    = m_bufferManager.buffer(EBufferInstance::FrameData);
  auto& instancedBatches = m_bufferManager.buffer(EBufferInstance::InstancesBatches);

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
  auto& glyphVertexBuffer   = m_bufferManager.buffer(EBufferInstance::GlyphVertices);
  auto& glyphTriangleBuffer = m_bufferManager.buffer(EBufferInstance::GlyphTriangles);
  auto& glyphPrimitives     = m_bufferManager.buffer(EBufferInstance::GlyphPrimitives);
  auto& renderItems         = m_bufferManager.buffer(EBufferInstance::GlyphRenderItems);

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
  auto& vertexPositions  = m_bufferManager.buffer(EBufferInstance::MeshletVertexPositions);
  auto& vertexAttributes = m_bufferManager.buffer(EBufferInstance::MeshletVertexAttributes);
  auto& triangles        = m_bufferManager.buffer(EBufferInstance::MeshletTriangles);
  auto& meshlets         = m_bufferManager.buffer(EBufferInstance::Meshlets);
  auto& meshletBounds    = m_bufferManager.buffer(EBufferInstance::MeshletBounds);
  auto& lods             = m_bufferManager.buffer(EBufferInstance::MeshletLods);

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

nvrhi::BufferHandle gfx::CRenderResourceManager::bufferHandle(EBufferInstance resource) const
{
  return m_bufferManager.handle(resource, m_frameIndex);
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