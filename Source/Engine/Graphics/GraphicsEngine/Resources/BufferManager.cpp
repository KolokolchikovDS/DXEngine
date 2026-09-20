module;
#include "Shared/SharedRenderTypes.h"
#include "Shared/SharedConstants.h"
#include <Core/CheckMacros.h>
#include <nvrhi/nvrhi.h>
module Engine.Graphics.BufferManager;

import Engine.Foundation.Constants;

constexpr size_t c_glyphVerticesCapacity   = 1024 * 1024;
constexpr size_t c_glyphPrimitivesCapacity = 1024 * 1024;
constexpr size_t c_glyphsCapacity          = 32 * 1024;
constexpr size_t c_textRenderQueueCapacity = 16 * 1024;
constexpr size_t c_textGroupMapCapacity    = 64 * 1024;

constexpr size_t c_verticesCapacity         = 64 * 1024;
constexpr size_t c_meshletsCapacity         = 16 * 1024;
constexpr size_t c_meshletTrianglesCapacity = 48 * 1024;
constexpr size_t c_lodsCapacity             = 1024;

constexpr size_t c_rtVertexFloatsCapacity = 1024 * 1024;
constexpr size_t c_rtIndexCountCapacity   = 1024 * 1024;
constexpr size_t c_rtInstanceCapacity     = RT_INSTANCE_DATA_CAPACITY;

constexpr size_t c_initialDebugLinesCapacity = 1024;
constexpr size_t c_initialTransformCapacity   = 4096;
constexpr size_t c_initialBatchesCapacity     = 64;
constexpr size_t c_initialMeshletCapacity     = 64 * 1024;
constexpr size_t c_initialMatrixCapacity      = 4096;
constexpr size_t c_indirectArgsCapacity       = 16;
constexpr size_t c_materialsCapacity          = 1024;
constexpr size_t c_meshletVisibilityUints     = MESHLET_VISIBILITY_UINTS;
constexpr size_t c_instanceVisibilityUints    = INSTANCE_VISIBILITY_UINTS;
constexpr size_t c_hzbInitialCapacity         = 3 * 1024 * 1024; // sum over pyramid levels of w*h for ~1800x1200

namespace
{
  void tryEmplaceBuffer(FHashFlatMap<gfx::EBufferInstance, gfx::CBuffer>& buffers, gfx::EBufferInstance key, gfx::CBuffer buffer)
  {
    auto [_, result] = buffers.try_emplace(key, std::move(buffer));
    CHECK_MSG(result, "The key has already been added")
  }

  bool isTransient(gfx::EBufferInstance instance)
  {
    switch (instance)
    {
      case gfx::EBufferInstance::FrameCounts:
      case gfx::EBufferInstance::MeshletCandidates:
      case gfx::EBufferInstance::VisibleInstanceMatrices:
      case gfx::EBufferInstance::VisibleMeshlets:
      case gfx::EBufferInstance::TransparentVisibleMeshlets:
      case gfx::EBufferInstance::MeshletCullArgs:
      case gfx::EBufferInstance::MeshletDrawArgs:
      case gfx::EBufferInstance::InstanceTransforms:
      case gfx::EBufferInstance::InstancesBatches:
      case gfx::EBufferInstance::FrameData:
      case gfx::EBufferInstance::XegtaoConstants:
      case gfx::EBufferInstance::TextRenderQueue:
      case gfx::EBufferInstance::TextGroupMap:
      case gfx::EBufferInstance::DebugLinesRenderQueue:
        return true;
      default:
        return false;
    }
  }

  size_t bufferMemoryBytes(const gfx::CBuffer& buffer)
  {
    if (buffer.bufferType() == gfx::EBufferType::Constant)
      return buffer.typeSize() * buffer.handleCount();
    return buffer.typeSize() * buffer.capacity() * buffer.handleCount();
  }
}

gfx::CBufferManager::CBufferManager(nvrhi::DeviceHandle device)
  : m_device{device}
{
  auto bufferInserter = [this](gfx::EBufferInstance key, gfx::CBuffer buffer)
  {
    tryEmplaceBuffer(m_buffers, key, std::move(buffer));
  };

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
      CBuffer{m_device, EBufferType::StructuredSrv, "Meshlet LODs", c_lodsCapacity, sizeof(MeshLod), 1});

  // Ray tracing geometry, float32: the scene reserves the exact sizes it needs on load, so these are
  // starting capacities only. One float per position or UV component, one uint per index.
  bufferInserter(
      EBufferInstance::RtVertexData,
      CBuffer{m_device, EBufferType::RawRayTracingSrv, "Ray Tracing Vertices", c_rtVertexFloatsCapacity, sizeof(float), 1});

  bufferInserter(
      EBufferInstance::RtIndexData,
      CBuffer{m_device, EBufferType::RawRayTracingSrv, "Ray Tracing Indices", c_rtIndexCountCapacity, sizeof(uint32), 1});

  // Rewritten by the scene whenever the instance list changes; a single copy is enough because the
  // structure build it belongs to runs in a command list of its own before the frame's own work.
  bufferInserter(
      EBufferInstance::RtInstanceData,
      CBuffer{m_device, EBufferType::StructuredSrv, "Ray Tracing Instances", c_rtInstanceCapacity, sizeof(GpuRtInstanceData), 1});

  bufferInserter(
      EBufferInstance::Materials,
      CBuffer{m_device, EBufferType::StructuredSrv, "Materials", c_materialsCapacity, sizeof(GpuMaterialData), 1});

  bufferInserter(
      EBufferInstance::TextRenderQueue,
      CBuffer{m_device, EBufferType::StructuredSrv, "Text Render Queue ", c_textRenderQueueCapacity, sizeof(core::CharacterRenderPayload),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::TextGroupMap,
      CBuffer{m_device, EBufferType::StructuredSrv, "Text Group Map ", c_textGroupMapCapacity, sizeof(TextGroupMapping),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::DebugLinesRenderQueue,
      CBuffer{m_device, EBufferType::StructuredSrv, "Debug Lines Render Queue ", c_initialDebugLinesCapacity, sizeof(DebugLineRenderItem),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::InstanceTransforms,
      CBuffer{m_device, EBufferType::StructuredSrv, "Instance Transforms ", c_initialTransformCapacity, sizeof(InstanceTransform),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::InstancesBatches,
      CBuffer{m_device, EBufferType::StructuredSrv, "Instanced Batches ", c_initialBatchesCapacity, sizeof(InstancedBatch),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::FrameData,
      CBuffer{m_device, EBufferType::Constant, "Frame Data ", 1, sizeof(FrameData),
              core::c_numFlyFrames});

  bufferInserter(
      EBufferInstance::XegtaoConstants,
      CBuffer{m_device, EBufferType::Constant, "XeGTAO Constants ", 1, sizeof(XegtaoConstants),
              core::c_numFlyFrames});

  // Transient Buffers (frame-local: written and consumed within one command list, single-buffered)
  bufferInserter(
      EBufferInstance::FrameCounts,
      CBuffer{m_device, EBufferType::RawUav, "Frame Counts ", 1, FRAME_COUNTERS_BUFFER_SIZE, 1});

  bufferInserter(
      EBufferInstance::MeshletCandidates,
      CBuffer{m_device, EBufferType::StructuredUav, "Meshlet Candidates ", c_initialMeshletCapacity, sizeof(MeshletCandidate),
              1});

  bufferInserter(
      EBufferInstance::VisibleInstanceMatrices,
      CBuffer{m_device, EBufferType::StructuredUav, "Visible Instance Matrices ", c_initialMatrixCapacity, sizeof(InstanceMatrices),
              1});

  bufferInserter(
      EBufferInstance::VisibleMeshlets,
      CBuffer{m_device, EBufferType::StructuredUav, "Visible Meshlets ", c_initialMeshletCapacity, sizeof(MeshletRenderItem),
              1});

  bufferInserter(
      EBufferInstance::TransparentVisibleMeshlets,
      CBuffer{m_device, EBufferType::StructuredUav, "Visible Transparent Meshlets ", c_initialMeshletCapacity, sizeof(MeshletRenderItem),
              1});

  bufferInserter(
      EBufferInstance::MeshletCullArgs,
      CBuffer{m_device, EBufferType::StructuredIndirectUav, "MeshletCullArgs ", c_indirectArgsCapacity, sizeof(DispatchIndirectArgs),
              1});

  bufferInserter(
      EBufferInstance::MeshletDrawArgs,
      CBuffer{m_device, EBufferType::StructuredIndirectUav, "MeshletDrawArgs ", c_indirectArgsCapacity, sizeof(DispatchIndirectArgs),
              1});

  // Persistent cross-frame visibility bitmasks. Each Prev/Curr pair shares one logical state
  // and their GPU handles are swapped each frame so reads see the previous frame's result.
  bufferInserter(
      EBufferInstance::MeshletVisibilityPrev,
      CBuffer{m_device, EBufferType::RawUav, "Meshlet Visibility Prev", c_meshletVisibilityUints, sizeof(uint32), 1});
  bufferInserter(
      EBufferInstance::MeshletVisibilityCurr,
      CBuffer{m_device, EBufferType::RawUav, "Meshlet Visibility Curr", c_meshletVisibilityUints, sizeof(uint32), 1});
  bufferInserter(
      EBufferInstance::MeshletSuspectPrev,
      CBuffer{m_device, EBufferType::RawUav, "Meshlet Suspect Prev", c_meshletVisibilityUints, sizeof(uint32), 1});
  bufferInserter(
      EBufferInstance::MeshletSuspectCurr,
      CBuffer{m_device, EBufferType::RawUav, "Meshlet Suspect Curr", c_meshletVisibilityUints, sizeof(uint32), 1});
  bufferInserter(
      EBufferInstance::InstanceVisibilityPrev,
      CBuffer{m_device, EBufferType::RawUav, "Instance Visibility Prev", c_instanceVisibilityUints, sizeof(uint32), 1});
  bufferInserter(
      EBufferInstance::InstanceVisibilityCurr,
      CBuffer{m_device, EBufferType::RawUav, "Instance Visibility Curr", c_instanceVisibilityUints, sizeof(uint32), 1});

  bufferInserter(
      EBufferInstance::HzbPrev,
      CBuffer{m_device, EBufferType::StructuredUav, "HZB Prev", c_hzbInitialCapacity, sizeof(float), 1});
  bufferInserter(
      EBufferInstance::HzbCurr,
      CBuffer{m_device, EBufferType::StructuredUav, "HZB Curr", c_hzbInitialCapacity, sizeof(float), 1});
}

size_t gfx::CBufferManager::totalMemoryBytes() const
{
  size_t total = 0;
  for (const auto& [_, buffer] : m_buffers)
    total += bufferMemoryBytes(buffer);
  return total;
}

size_t gfx::CBufferManager::transientMemoryBytes() const
{
  size_t total = 0;
  for (const auto& [instance, buffer] : m_buffers)
    if (isTransient(instance))
      total += bufferMemoryBytes(buffer);
  return total;
}

size_t gfx::CBufferManager::geometryMemoryBytes() const
{
  return totalMemoryBytes() - transientMemoryBytes();
}