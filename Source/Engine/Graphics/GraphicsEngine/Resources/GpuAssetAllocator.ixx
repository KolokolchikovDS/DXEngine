module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.GpuAssetAllocator;

import Engine.Graphics.BufferManager;
import Engine.Graphics.BindlessTextureArray;
import Engine.Graphics.Core.Types;
import Engine.Graphics.RHI.DX12.FormatUtils;
import Engine.Graphics.RHI.DX12.GpuProfiler;
import Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.IdsExport;
import Engine.Foundation.Logger;

namespace gfx
{
  // Bytes into the shared ray tracing vertex and index buffers where one mesh's geometry starts, as the
  // acceleration structure build addresses them (see GpuRtInstanceData).
  export struct RtGeometryOffsets
  {
    uint32 vertexOffsetBytes = 0;
    uint32 indexOffsetBytes  = 0;
  };

  export class CGpuAssetAllocator
  {
  public:
    CGpuAssetAllocator(nvrhi::DeviceHandle device, CBufferManager& bufferManager);

    void allocateFont(core::GpuFontData font);
    core::CGpuMeshId allocateMesh(core::MeshletGeometry meshletGeo);
    FVector<core::CGpuMeshId> allocateMeshes(FVector<core::MeshletGeometry>& geometries);
    core::CGpuTextureId allocateTexture(const core::DecodedTextureData& texture);
    int32 allocateMaterial(const GpuMaterialData& material);

    void beginUpload();
    void flushUpload();

    nvrhi::TextureHandle textureHandle(core::CGpuTextureId id) const;
    uint32 textureDescriptorIndex(core::CGpuTextureId id) const;
    nvrhi::BindingLayoutHandle bindlessTextureLayout() const;
    nvrhi::DescriptorTableHandle bindlessTextureTable() const;
    const MeshRenderItem& meshletRenderItem(core::CGpuMeshId id) const;

    // Bottom level structure of an uploaded mesh, built from its ray tracing geometry. Null when the
    // device cannot trace rays, and for meshes that carry no triangle list of their own.
    nvrhi::rt::AccelStructHandle meshBlas(core::CGpuMeshId id) const;

    // Where the mesh's ray tracing geometry sits, once its structure has been built; zeroes for a mesh
    // without one.
    RtGeometryOffsets meshRtOffsets(core::CGpuMeshId id) const;

    // Builds the bottom level structures of the meshes whose ray tracing geometry was uploaded but
    // not built yet, at most budget of them; returns how many structures were built.
    size_t buildPendingMeshBlas(nvrhi::CommandListHandle cmdList, size_t budget);

    // How many meshes are still waiting for their bottom level structure, that is how far the scene
    // is from having every mesh traceable.
    size_t pendingMeshBlas() const noexcept { return m_pendingMeshBlas.size(); }

    size_t textureMemoryBytes() const;
    size_t meshCount() const { return m_meshletRenderItems.size(); }
    size_t textureCount() const { return m_textures.size(); }

  private:
    struct TextureSlot
    {
      nvrhi::TextureHandle handle;
      uint32 descriptorIndex = 0;
    };

    nvrhi::CommandListHandle acquireCommandList(bool& ownsList);
    void submitCommandList(nvrhi::CommandListHandle cmdList);
    core::CGpuMeshId allocateMeshOnList(nvrhi::CommandListHandle cmdList, core::MeshletGeometry meshletGeo);
    void reserveGeometryBuffers(nvrhi::CommandListHandle cmdList, const FVector<core::MeshletGeometry>& geometries);

    nvrhi::DeviceHandle m_device;
    CBufferManager& m_bufferManager;
    CBindlessTextureArray m_bindlessTextures;
    FHashFlatMap<core::CGpuMeshId, MeshRenderItem> m_meshletRenderItems;
    FHashFlatMap<core::CGpuTextureId, TextureSlot> m_textures;
    nvrhi::CommandListHandle m_uploadList;
    bool m_rayTracingEnabled = false;
    FHashFlatMap<core::CGpuMeshId, nvrhi::rt::AccelStructHandle> m_meshBlas;

    // Meshes whose ray tracing geometry has been uploaded, waiting for the frame that builds their
    // bottom level structure (see buildPendingMeshBlas).
    struct PendingMeshBlas
    {
      core::CGpuMeshId meshId;
      uint64 vertexOffset = 0;
      uint64 indexOffset  = 0;
      uint32 vertexCount  = 0;
      uint32 indexCount   = 0;
    };
    FVector<PendingMeshBlas> m_pendingMeshBlas;

    // Offsets of the built structures' geometry, next to the handles for the same reason the shadow
    // pass needs them: to look a hit's triangle up in the shared buffers.
    FHashFlatMap<core::CGpuMeshId, RtGeometryOffsets> m_meshRtOffsets;
  };
}