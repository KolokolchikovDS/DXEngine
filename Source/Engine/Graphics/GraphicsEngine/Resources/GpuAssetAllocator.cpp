module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
#include <algorithm>
module Engine.Graphics.GpuAssetAllocator;

import Engine.Graphics.Utils;
import Engine.Graphics.RHI.DX12.FormatUtils;
import Engine.Graphics.RHI.DX12.GpuProfiler;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.IdsExport;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;

constexpr size_t c_bindlessTextureCapacity = 256;

// Hard limit of the material texture table, baked into the bindless layout at creation:
// the table itself starts at c_bindlessTextureCapacity and grows on demand up to this.
// Large scenes (bistro publishes 332 textures) need the growth path to actually work.
constexpr size_t c_bindlessTextureMaxCapacity = 4096;


gfx::CGpuAssetAllocator::CGpuAssetAllocator(nvrhi::DeviceHandle device, CBufferManager& bufferManager)
  : m_device{device},
    m_bufferManager{bufferManager},
    m_bindlessTextures{m_device, c_bindlessTextureCapacity, c_bindlessTextureMaxCapacity, "AssetTextures"}
{
  m_rayTracingEnabled = m_device->queryFeatureSupport(nvrhi::Feature::RayTracingAccelStruct);

  auto cmdList = createCommandList(m_device);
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
    defaultMaterial.specularTextureIndex = 0;
    defaultMaterial.specularColorTextureIndex = 0;
    defaultMaterial.flags = 0;
    defaultMaterial.baseColorFactor = Vec4{1.0f, 1.0f, 1.0f, 1.0f};
    defaultMaterial.emissiveFactor = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    defaultMaterial.metallicRoughnessFactor = Vec2{1.0f, 1.0f};
    defaultMaterial.normalScale = 1.0f;
    defaultMaterial.occlusionStrength = 1.0f;
    defaultMaterial.emissiveStrength = 1.0f;
    defaultMaterial.specularColorFactor = Vec4{1.0f, 1.0f, 1.0f, 1.0f};
    defaultMaterial.ior = 1.5f;
    defaultMaterial.baseColorTransform.scale = {1.0f, 1.0f};
    defaultMaterial.metallicRoughnessTransform.scale = {1.0f, 1.0f};
    defaultMaterial.normalTransform.scale = {1.0f, 1.0f};
    defaultMaterial.occlusionTransform.scale = {1.0f, 1.0f};
    defaultMaterial.emissiveTransform.scale = {1.0f, 1.0f};
    defaultMaterial.specularTransform.scale = {1.0f, 1.0f};
    defaultMaterial.specularColorTransform.scale = {1.0f, 1.0f};
    materials.appendData(cmdList, &defaultMaterial, 1);
  }
  cmdList->close();
  m_device->executeCommandList(cmdList);
}

void gfx::CGpuAssetAllocator::allocateFont(core::GpuFontData font)
{
  auto& glyphVertexBuffer   = m_bufferManager.buffer(EBufferInstance::GlyphVertices);
  auto& glyphTriangleBuffer = m_bufferManager.buffer(EBufferInstance::GlyphTriangles);
  auto& glyphPrimitives     = m_bufferManager.buffer(EBufferInstance::GlyphPrimitives);
  auto& renderItems         = m_bufferManager.buffer(EBufferInstance::GlyphRenderItems);

  const auto verticesBase  = static_cast<uint32>(glyphVertexBuffer.count());
  const auto trianglesBase = static_cast<uint32>(glyphTriangleBuffer.count());

  auto cmdList = createCommandList(m_device);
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

void gfx::CGpuAssetAllocator::beginUpload()
{
  if (m_uploadList)
    return;

  m_uploadList = createCommandList(m_device);
  m_uploadList->open();
}

void gfx::CGpuAssetAllocator::flushUpload()
{
  if (!m_uploadList)
    return;

  m_uploadList->close();
  m_device->executeCommandList(m_uploadList);
  m_uploadList = nullptr;
}

nvrhi::CommandListHandle gfx::CGpuAssetAllocator::acquireCommandList(bool& ownsList)
{
  if (m_uploadList)
    return m_uploadList;

  auto cmdList = createCommandList(m_device);
  cmdList->open();
  ownsList = true;
  return cmdList;
}

void gfx::CGpuAssetAllocator::submitCommandList(nvrhi::CommandListHandle cmdList)
{
  cmdList->close();
  m_device->executeCommandList(cmdList);
}

core::CGpuTextureId gfx::CGpuAssetAllocator::allocateTexture(const core::DecodedTextureData& texture)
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

  auto ownsList = false;
  auto cmdList  = acquireCommandList(ownsList);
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

  if (ownsList)
    submitCommandList(cmdList);

  auto id = core::CGpuTextureId{};
  const auto idx = m_bindlessTextures.allocate(handle);
  m_textures.emplace(id, TextureSlot{handle, idx});
  return id;
}

int32 gfx::CGpuAssetAllocator::allocateMaterial(const GpuMaterialData& material)
{
  auto& materials = m_bufferManager.buffer(EBufferInstance::Materials);

  auto ownsList = false;
  auto cmdList  = acquireCommandList(ownsList);
  {
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};
    materials.appendData(cmdList, &material, 1);
  }

  m_materialFlags.push_back(material.flags);

  if (ownsList)
    submitCommandList(cmdList);

  return static_cast<int32>(materials.count()) - 1;
}

uint32 gfx::CGpuAssetAllocator::materialFlags(int32 materialIndex) const
{
  if (materialIndex < 0 || static_cast<size_t>(materialIndex) >= m_materialFlags.size())
    return 0;

  return m_materialFlags[static_cast<size_t>(materialIndex)];
}

core::CGpuMeshId gfx::CGpuAssetAllocator::allocateMesh(core::MeshletGeometry meshletGeo)
{
  auto ownsList      = false;
  const auto cmdList = acquireCommandList(ownsList);

  const auto meshId = allocateMeshOnList(cmdList, std::move(meshletGeo));

  if (ownsList)
    submitCommandList(cmdList);

  return meshId;
}

FVector<core::CGpuMeshId> gfx::CGpuAssetAllocator::allocateMeshes(FVector<core::MeshletGeometry>& geometries)
{
  auto ownsList      = false;
  const auto cmdList = acquireCommandList(ownsList);

  reserveGeometryBuffers(cmdList, geometries);

  FVector<core::CGpuMeshId> meshIds;
  meshIds.reserve(geometries.size());
  for (auto& geometry : geometries)
    meshIds.push_back(allocateMeshOnList(cmdList, std::move(geometry)));

  if (ownsList)
    submitCommandList(cmdList);

  return meshIds;
}

void gfx::CGpuAssetAllocator::reserveGeometryBuffers(nvrhi::CommandListHandle cmdList, const FVector<core::MeshletGeometry>& geometries)
{
  size_t vertexCount   = 0;
  size_t meshletCount  = 0;
  size_t triangleCount = 0;
  size_t lodCount      = 0;
  size_t rtVertexFloats = 0;
  size_t rtIndexCount   = 0;

  for (const auto& geometry : geometries)
  {
    vertexCount += geometry.vertexPos.size();
    meshletCount += geometry.meshlets.size();
    triangleCount += geometry.meshletTriangleIndices.size();
    lodCount += geometry.lods.size();
    rtVertexFloats += geometry.rtVertices.size();
    rtIndexCount += geometry.rtIndices.size();
  }

  auto& vertexPositions  = m_bufferManager.buffer(EBufferInstance::MeshletVertexPositions);
  auto& vertexAttributes = m_bufferManager.buffer(EBufferInstance::MeshletVertexAttributes);
  auto& meshlets         = m_bufferManager.buffer(EBufferInstance::Meshlets);
  auto& meshletBounds    = m_bufferManager.buffer(EBufferInstance::MeshletBounds);
  auto& triangles        = m_bufferManager.buffer(EBufferInstance::MeshletTriangles);
  auto& lods             = m_bufferManager.buffer(EBufferInstance::MeshletLods);

  vertexPositions.reserve(cmdList, vertexPositions.count() + vertexCount);
  vertexAttributes.reserve(cmdList, vertexAttributes.count() + vertexCount);
  meshlets.reserve(cmdList, meshlets.count() + meshletCount);
  meshletBounds.reserve(cmdList, meshletBounds.count() + meshletCount);
  triangles.reserve(cmdList, triangles.count() + triangleCount);
  lods.reserve(cmdList, lods.count() + lodCount);

  if (m_rayTracingEnabled)
  {
    auto& rtVertices = m_bufferManager.buffer(EBufferInstance::RtVertexData);
    auto& rtIndices  = m_bufferManager.buffer(EBufferInstance::RtIndexData);
    rtVertices.reserve(cmdList, rtVertices.count() + rtVertexFloats);
    rtIndices.reserve(cmdList, rtIndices.count() + rtIndexCount);
  }
}

core::CGpuMeshId gfx::CGpuAssetAllocator::allocateMeshOnList(nvrhi::CommandListHandle cmdList, core::MeshletGeometry meshletGeo)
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
  const auto meshKey                    = core::CGpuMeshId{};

  for (auto& meshlet : meshletGeo.meshlets)
  {
    meshlet.vertexOffset += globalVertexBase;
    meshlet.triangleOffset += globalMeshletTrianglesBase;
  }

  for (auto& lod : meshletGeo.lods)
    lod.meshletOffset += globalMeshletBase;

  {
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};

    vertexPositions.appendData(cmdList, meshletGeo.vertexPos.data(), meshletGeo.vertexPos.size());
    vertexAttributes.appendData(cmdList, meshletGeo.vertexAttrs.data(), meshletGeo.vertexAttrs.size());
    triangles.appendData(cmdList, meshletGeo.meshletTriangleIndices.data(), meshletGeo.meshletTriangleIndices.size());
    meshlets.appendData(cmdList, meshletGeo.meshlets.data(), meshletGeo.meshlets.size());
    meshletBounds.appendData(cmdList, meshletGeo.meshletBounds.data(), meshletGeo.meshletBounds.size());
    lods.appendData(cmdList, meshletGeo.lods.data(), meshletGeo.lods.size());
  }

  // Ray tracing geometry of the mesh is uploaded here, next to the meshlet data; the bottom level
  // structure over it is built by a later frame (buildPendingMeshBlas), because a scene hands over
  // all of its meshes in one submission and that is too much acceleration structure work at once.
  if (m_rayTracingEnabled && !meshletGeo.rtIndices.empty())
  {
    auto& rtVertices = m_bufferManager.buffer(EBufferInstance::RtVertexData);
    auto& rtIndices  = m_bufferManager.buffer(EBufferInstance::RtIndexData);

    PendingMeshBlas pending;
    pending.meshId      = meshKey;
    pending.indexCount  = static_cast<uint32>(meshletGeo.rtIndices.size());
    pending.vertexCount = static_cast<uint32>(meshletGeo.rtVertices.size() / RT_VERTEX_STRIDE_FLOATS);
    // The build addresses the buffers in bytes, both of which collect the geometry of the whole
    // scene: the mesh starts where the data of the meshes before it ended.
    pending.vertexOffset = static_cast<uint64>(rtVertices.count()) * sizeof(float);
    pending.indexOffset  = static_cast<uint64>(rtIndices.count()) * sizeof(uint32);

    rtVertices.appendData(cmdList, meshletGeo.rtVertices.data(), meshletGeo.rtVertices.size());
    rtIndices.appendData(cmdList, meshletGeo.rtIndices.data(), meshletGeo.rtIndices.size());

    m_pendingMeshBlas.push_back(pending);
  }

  MeshRenderItem res;
  res.lodBufferOffset   = globalLodsBase;
  res.lodsCount         = static_cast<uint32>(meshletGeo.lods.size());
  res.lod0MeshletsCount = meshletGeo.lods.empty() ? 0 : meshletGeo.lods[0].meshletCount;
  res.materialIdx       = meshletGeo.materialIdx >= 0 ? static_cast<uint32>(meshletGeo.materialIdx) : 0u;
  res.meshBounds        = meshletGeo.meshBounds;

  const uint32 shadowLodIndex = meshletGeo.lods.empty()
      ? 0
      : std::min(meshletGeo.shadowLodIndex, static_cast<uint32>(meshletGeo.lods.size()) - 1);
  res.shadowLodOffset = globalLodsBase + shadowLodIndex;
  res.shadowLodCount  = meshletGeo.lods.empty() ? 0 : 1;

  m_meshletRenderItems.emplace(meshKey, std::move(res));
  return meshKey;
}

nvrhi::TextureHandle gfx::CGpuAssetAllocator::textureHandle(core::CGpuTextureId id) const
{
  if (auto it = m_textures.find(id); it != m_textures.end())
    return it->second.handle;
  return nullptr;
}

uint32 gfx::CGpuAssetAllocator::textureDescriptorIndex(core::CGpuTextureId id) const
{
  if (auto it = m_textures.find(id); it != m_textures.end())
    return it->second.descriptorIndex;
  return 0;
}

nvrhi::BindingLayoutHandle gfx::CGpuAssetAllocator::bindlessTextureLayout() const
{
  return m_bindlessTextures.layout();
}

nvrhi::DescriptorTableHandle gfx::CGpuAssetAllocator::bindlessTextureTable() const
{
  return m_bindlessTextures.descriptorTable();
}

const gfx::MeshRenderItem& gfx::CGpuAssetAllocator::meshletRenderItem(core::CGpuMeshId id) const
{
  if (auto it = m_meshletRenderItems.find(id); it != m_meshletRenderItems.end())
    return it->second;
  BROKEN_INVARIANT("Mesh id not found");
}

nvrhi::rt::AccelStructHandle gfx::CGpuAssetAllocator::meshBlas(core::CGpuMeshId id) const
{
  if (auto it = m_meshBlas.find(id); it != m_meshBlas.end())
    return it->second;
  return nullptr;
}

gfx::RtGeometryOffsets gfx::CGpuAssetAllocator::meshRtOffsets(core::CGpuMeshId id) const
{
  if (auto it = m_meshRtOffsets.find(id); it != m_meshRtOffsets.end())
    return it->second;
  return {};
}

size_t gfx::CGpuAssetAllocator::buildPendingMeshBlas(nvrhi::CommandListHandle cmdList, size_t budget)
{
  if (!m_rayTracingEnabled || budget == 0)
    return 0;

  auto& rtVertices = m_bufferManager.buffer(EBufferInstance::RtVertexData);
  auto& rtIndices  = m_bufferManager.buffer(EBufferInstance::RtIndexData);

  size_t built = 0;
  while (built < budget && !m_pendingMeshBlas.empty())
  {
    const auto pending = m_pendingMeshBlas.back();
    m_pendingMeshBlas.pop_back();

    const auto geometry = nvrhi::rt::GeometryDesc{}
                              .setTriangles(nvrhi::rt::GeometryTriangles{}
                                                .setIndexBuffer(rtIndices.handle())
                                                .setVertexBuffer(rtVertices.handle())
                                                .setIndexFormat(nvrhi::Format::R32_UINT)
                                                .setVertexFormat(nvrhi::Format::RGB32_FLOAT)
                                                .setVertexStride(sizeof(float) * RT_VERTEX_STRIDE_FLOATS)
                                                .setIndexOffset(pending.indexOffset)
                                                .setVertexOffset(pending.vertexOffset)
                                                .setIndexCount(pending.indexCount)
                                                .setVertexCount(pending.vertexCount))
                              .setFlags(nvrhi::rt::GeometryFlags::Opaque);

    auto blas = m_device->createAccelStruct(nvrhi::rt::AccelStructDesc{}
                                                .addBottomLevelGeometry(geometry)
                                                .setBuildFlags(nvrhi::rt::AccelStructBuildFlags::PreferFastBuild)
                                                .setDebugName("MeshBlas"));
    CHECK_MSG(blas, "Failed to create the bottom level acceleration structure of a mesh");
    cmdList->buildBottomLevelAccelStruct(blas, &geometry, 1, nvrhi::rt::AccelStructBuildFlags::PreferFastBuild);

    m_meshBlas.emplace(pending.meshId, blas);
    m_meshRtOffsets.emplace(pending.meshId, RtGeometryOffsets{static_cast<uint32>(pending.vertexOffset), static_cast<uint32>(pending.indexOffset)});
    ++built;
  }

  return built;
}

size_t gfx::CGpuAssetAllocator::textureMemoryBytes() const
{
  size_t total = 0;
  for (const auto& [_, slot] : m_textures)
    if (slot.handle)
      total += gfx::textureMemoryBytes(slot.handle->getDesc());
  return total;
}