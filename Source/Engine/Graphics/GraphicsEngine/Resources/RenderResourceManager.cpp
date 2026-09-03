module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
#include <algorithm>
#include <cstring>
#include <numeric>
module Engine.Graphics.RenderResourceManager;

import Engine.Foundation.Logger;

static_assert(sizeof(LightData) == 64, "LightData must stay 64 bytes to match the HLSL cbuffer array stride");
static_assert(sizeof(FrameData) == 4736, "FrameData must stay 4736 bytes to match the HLSL cbuffer size");

constexpr size_t c_bindlessTextureCapacity = 256;
constexpr size_t c_instancedBatchReserve   = 512;


gfx::CRenderResourceManager::CRenderResourceManager(nvrhi::DeviceHandle pDevice, const dx12::CD3D12FrameManager& fm)
  : m_device{pDevice},
    m_bufferManager{m_device},
    m_textureManager{m_device, fm},
    m_samplers{m_device},
    m_bindlessTextures{m_device, c_bindlessTextureCapacity, "AssetTextures"}
{
  m_instancedBatchesLocal.reserve(c_instancedBatchReserve);

  {
    nvrhi::BufferDesc readbackDesc;
    readbackDesc.byteSize  = FRAME_COUNTERS_BUFFER_SIZE;
    readbackDesc.debugName = "FrameCountersReadback";
    readbackDesc.cpuAccess = nvrhi::CpuAccessMode::Read;
    readbackDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);
    for (size_t idx = 0; idx < core::c_numFlyFrames; ++idx)
      m_countersReadback.push_back(m_device->createBuffer(readbackDesc));
  }

  auto cmdList = m_device->createCommandList();
  cmdList->open();
  {
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};

    auto whiteFallbackDesc = nvrhi::TextureDesc{}
                                   .setDimension(nvrhi::TextureDimension::Texture2D)
                                   .setWidth(1)
                                   .setHeight(1)
                                   .setMipLevels(1)
                                   .setFormat(nvrhi::Format::SRGBA8_UNORM)
                                   .setDebugName("WhiteFallback");
    whiteFallbackDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);
    auto whiteFallback = m_device->createTexture(whiteFallbackDesc);
    CHECK_MSG(whiteFallback, "Failed to create white fallback texture")

    const std::byte whitePixels[4] = {std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}, std::byte{0xFF}};
    cmdList->beginTrackingTextureState(whiteFallback, nvrhi::AllSubresources, nvrhi::ResourceStates::CopyDest);
    cmdList->writeTexture(whiteFallback, 0, 0, whitePixels, 4);
    cmdList->setPermanentTextureState(whiteFallback, nvrhi::ResourceStates::ShaderResource);
    m_bindlessTextures.allocate(whiteFallback);

    auto& materials = m_bufferManager.buffer(EBufferInstance::Materials);
    GpuMaterialData defaultMaterial{};
    defaultMaterial.baseColorTextureIndex = 0;
    defaultMaterial.metallicRoughnessTextureIndex = 0;
    defaultMaterial.normalTextureIndex = 0;
    defaultMaterial.occlusionTextureIndex = 0;
    defaultMaterial.emissiveTextureIndex = 0;
    defaultMaterial.flags = 0;
    defaultMaterial.baseColorFactor = Vec4{1.0f, 1.0f, 1.0f, 1.0f};
    defaultMaterial.emissiveFactor = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    defaultMaterial.metallicRoughnessFactor = Vec2{1.0f, 1.0f};
    materials.appendData(cmdList, &defaultMaterial, 1);
  }
  cmdList->close();
  m_device->executeCommandList(cmdList);
}

void gfx::CRenderResourceManager::updateResources(const core::SceneRenderInfo& renderInfo, const nvrhi::FramebufferInfoEx& fbInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

  if (renderInfo.gpuStatsEnabled && m_frameCount >= 2 * GPU_STATS_SAMPLE_INTERVAL &&
      m_frameCount % GPU_STATS_SAMPLE_INTERVAL == 0)
  {
    const auto readIdx = m_frameCount % core::c_numFlyFrames;
auto* pData = m_device->mapBuffer(m_countersReadback[readIdx], nvrhi::CpuAccessMode::Read);
    if (pData)
    {
      std::memcpy(&m_gpuCounters, pData, sizeof(GpuCounters));
      m_device->unmapBuffer(m_countersReadback[readIdx]);
      m_gpuCountersValid = true;
    }
  }

  auto& instanceTransforms = m_bufferManager.buffer(EBufferInstance::InstanceTransforms);
  auto& textRenderQueue  = m_bufferManager.buffer(EBufferInstance::TextRenderQueue);
  auto& textGroupMap     = m_bufferManager.buffer(EBufferInstance::TextGroupMap);
  auto& debugLines       = m_bufferManager.buffer(EBufferInstance::DebugLinesRenderQueue);
  auto& frameDataBuff    = m_bufferManager.buffer(EBufferInstance::FrameData);
  auto& instancedBatches = m_bufferManager.buffer(EBufferInstance::InstancesBatches);
  auto& meshletCandidates = m_bufferManager.buffer(EBufferInstance::MeshletCandidates);
  auto& visibleMeshlets   = m_bufferManager.buffer(EBufferInstance::VisibleMeshlets);
  auto& transparentVisibleMeshlets = m_bufferManager.buffer(EBufferInstance::TransparentVisibleMeshlets);
  auto& visibleInstanceMatrices = m_bufferManager.buffer(EBufferInstance::VisibleInstanceMatrices);

  auto cmdList = m_device->createCommandList();
  cmdList->open();
  {
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};

    updateLocalInstancedBatches(renderInfo);

    instanceTransforms.updateData(cmdList, m_frameIndex, renderInfo.instanceTransforms.data(), renderInfo.instanceTransforms.size());
    textRenderQueue.updateData(cmdList, m_frameIndex, renderInfo.characters.data(), renderInfo.characters.size());
    debugLines.updateData(cmdList, m_frameIndex, renderInfo.debugLines.data(), renderInfo.debugLines.size());
    instancedBatches.updateData(cmdList, m_frameIndex, m_instancedBatchesLocal.data(), m_instancedBatchesLocal.size());

    buildTextGroupMap(renderInfo.characters);
    textGroupMap.updateData(cmdList, m_frameIndex, m_textGroupMapLocal.data(), m_textGroupMapLocal.size());

    meshletCandidates.reserve(cmdList, m_maxVisibleMeshlets);
    visibleMeshlets.reserve(cmdList, m_maxVisibleMeshlets);
    transparentVisibleMeshlets.reserve(cmdList, m_maxVisibleMeshlets);
    visibleInstanceMatrices.reserve(cmdList, renderInfo.instanceTransforms.size());

    const auto invView = renderInfo.camera.view.inverse();
    const auto camPos = math::extractTranslation(invView);

    FrameData frameData{};
    frameData.camera            = renderInfo.camera;
    frameData.resolution        = Vec2{static_cast<float>(fbInfo.width), static_cast<float>(fbInfo.height)};
    frameData.cameraPosition    = Vec4{camPos.x(), camPos.y(), camPos.z(), 1.0f};
    frameData.lightCount        = std::min(static_cast<uint32>(renderInfo.lights.size()), static_cast<uint32>(MAX_LIGHTS));
    frameData.renderMode        = renderInfo.renderMode;
    frameData.maxVisibleMeshlets = m_maxVisibleMeshlets;
    frameData.cullingFlags       = renderInfo.cullingFlags;
    frameData.sun               = renderInfo.sun;
    for (uint32 idx = 0; idx < frameData.lightCount; ++idx)
      frameData.lights[idx] = renderInfo.lights[idx];

    frameDataBuff.updateData(cmdList, m_frameIndex, &frameData, 1);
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
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};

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

core::CGpuTextureId gfx::CRenderResourceManager::allocateTexture(const core::DecodedTextureData& texture)
{
  if (!texture.valid || texture.pixels.empty())
  {
    logError("Failed to allocate texture, invalid data: ", texture.debugName);
    return core::CGpuTextureId::invalid();
  }

  const auto format = dx12::dxgiFormatToNvrhiFormat(texture.dxgiFormat);
  if (format == nvrhi::Format::UNKNOWN)
  {
    logError("Failed to allocate texture, unsupported format: ", texture.debugName);
    return core::CGpuTextureId::invalid();
  }

  auto desc = nvrhi::TextureDesc{}
              .setDimension(nvrhi::TextureDimension::Texture2D)
              .setWidth(texture.width)
              .setHeight(texture.height)
              .setMipLevels(texture.mipLevels)
              .setFormat(format)
              .setIsRenderTarget(false)
              .setIsUAV(false)
              .setDebugName(texture.debugName.data());
  desc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);

  auto handle = m_device->createTexture(desc);
  CHECK_MSG(handle, "Failed to create texture: " + texture.debugName)

  auto cmdList = m_device->createCommandList();
  cmdList->open();
  {
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};

    const auto& fmtInfo = nvrhi::getFormatInfo(desc.format);
    size_t offset       = 0;
    for (uint32 mip = 0; mip < texture.mipLevels; ++mip)
    {
      const uint32 mipWidth     = std::max(texture.width >> mip, 1u);
      const uint32 mipHeight    = std::max(texture.height >> mip, 1u);
      const uint32 blocksX      = (mipWidth + fmtInfo.blockSize - 1) / fmtInfo.blockSize;
      const uint32 blocksY      = (mipHeight + fmtInfo.blockSize - 1) / fmtInfo.blockSize;
      const size_t rowPitch     = static_cast<size_t>(blocksX) * fmtInfo.bytesPerBlock;
      const size_t mipRowCount  = blocksY;
      const size_t mipSize      = rowPitch * mipRowCount;

      cmdList->writeTexture(handle, 0, mip, texture.pixels.data() + offset, rowPitch);
      offset += mipSize;
    }

    cmdList->setPermanentTextureState(handle, nvrhi::ResourceStates::ShaderResource);
  }
  cmdList->close();
  m_device->executeCommandList(cmdList);

  auto id = core::CGpuTextureId{};
  m_textures.emplace(id, handle);
  const auto idx = m_bindlessTextures.allocate(handle);
  m_textureIndices.emplace(id, idx);
  return id;
}

int32 gfx::CRenderResourceManager::allocateMaterial(const GpuMaterialData& material)
{
  auto& materials = m_bufferManager.buffer(EBufferInstance::Materials);

  auto cmdList = m_device->createCommandList();
  cmdList->open();
  {
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};
    materials.appendData(cmdList, &material, 1);
  }
  cmdList->close();
  m_device->executeCommandList(cmdList);

  return static_cast<int32>(materials.count()) - 1;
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
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};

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
  res.materialIdx       = meshletGeo.materialIdx >= 0 ? static_cast<uint32>(meshletGeo.materialIdx) : 0u;
  res.meshBounds        = meshletGeo.meshBounds;

  auto key = core::CGpuMeshId{};
  m_meshletRenderItems.emplace(key, std::move(res));
  return key;
}

nvrhi::BufferHandle gfx::CRenderResourceManager::bufferHandle(EBufferInstance resource) const
{
  return m_bufferManager.handle(resource, m_frameIndex);
}

nvrhi::TextureHandle gfx::CRenderResourceManager::textureHandle(ETextureInstance texture) const
{
  return m_textureManager.handle(texture, m_frameIndex);
}

nvrhi::TextureHandle gfx::CRenderResourceManager::textureHandle(core::CGpuTextureId id) const
{
  if (auto it = m_textures.find(id); it != m_textures.end())
    return it->second;
  return nullptr;
}

uint32 gfx::CRenderResourceManager::textureDescriptorIndex(core::CGpuTextureId id) const
{
  if (auto it = m_textureIndices.find(id); it != m_textureIndices.end())
    return it->second;
  return 0;
}

nvrhi::BindingLayoutHandle gfx::CRenderResourceManager::bindlessTextureLayout() const
{
  return m_bindlessTextures.layout();
}

nvrhi::DescriptorTableHandle gfx::CRenderResourceManager::bindlessTextureTable() const
{
  return m_bindlessTextures.descriptorTable();
}

nvrhi::SamplerHandle gfx::CRenderResourceManager::samplerHandle(ESamplerInstance sampler) const
{
  return m_samplers.handle(sampler);
}

dx12::GpuMemoryInfo gfx::CRenderResourceManager::gpuMemoryInfo() const
{
  return dx12::queryGpuMemoryInfo(m_device);
}

const gfx::MeshRenderItem& gfx::CRenderResourceManager::meshletRenderItem(core::CGpuMeshId id) const
{
  if (auto it = m_meshletRenderItems.find(id); it != m_meshletRenderItems.end())
    return it->second;
  BROKEN_INVARIANT("Mesh id not found");
}

void gfx::CRenderResourceManager::buildTextGroupMap(const FVector<core::CharacterRenderPayload>& characters)
{
  m_textGroupMapLocal.clear();

  const auto groupCount = std::accumulate(
      characters.begin(),
      characters.end(),
      size_t{0},
      [](size_t total, const core::CharacterRenderPayload& character) { return total + character.glyphletCount; });
  m_textGroupMapLocal.reserve(groupCount);

  for (size_t idx = 0; idx < characters.size(); ++idx)
  {
    const auto& character = characters[idx];
    for (uint32 chunk = 0; chunk < character.glyphletCount; ++chunk)
      m_textGroupMapLocal.push_back(TextGroupMapping{static_cast<uint32>(idx), character.glyphIndex + chunk});
  }
}

void gfx::CRenderResourceManager::updateLocalInstancedBatches(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  m_instancedBatchesLocal.clear();

  size_t worstCaseMeshlets = 0;
  for (const auto& batch : renderInfo.batches)
  {
    const auto& renderItem = meshletRenderItem(batch.meshId);

    worstCaseMeshlets += batch.instanceCount * renderItem.lod0MeshletsCount;

    InstancedBatch payload;
    payload.lodsOffset      = renderItem.lodBufferOffset;
    payload.lodsCount       = renderItem.lodsCount;
    payload.instanceOffset  = batch.firstInstance;
    payload.instanceCount   = batch.instanceCount;
    payload.materialIndex   = renderItem.materialIdx;
    payload.maxMeshletCount = renderItem.lod0MeshletsCount;
    payload.meshBounds      = renderItem.meshBounds;
    m_instancedBatchesLocal.push_back(std::move(payload));
  }

  m_maxVisibleMeshlets = static_cast<uint32>(
      std::max<size_t>(1, static_cast<size_t>(static_cast<double>(worstCaseMeshlets) * MESHLET_CANDIDATE_BUDGET_FACTOR)));
}
