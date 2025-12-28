module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Buffers.Manager;

import Engine.Graphics.Resources.Buffers.GpuMesh;
import Engine.Graphics.Resources.Utils;

import Engine.Graphics.Core.Types;

import Engine.Foundation.InstanceId;
import Engine.Foundation.Constants;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;


namespace gfx
{
  export class CGpuBuffersManager
  {
  public:
    using InstanceDataBuffer    = CStructuredBuffer<core::SGpuInstanceData, core::c_numFrameBuffers, core::c_maxInstances>;
    using InstanceIndicesBuffer = CStructuredBuffer<core::CInstanceId, core::c_numFrameBuffers, core::c_maxInstances>;

    using GlyphVertexBuffer       = CStructuredBuffer<Vec2, 1, 1024>; // TODO: need calculate vertex count for all Glyphs
    using GlyphIndexBuffer        = CStructuredBuffer<Vec3UI, 1, 1024>; // TODO: need calculate triangles count for all Glyphs
    using GlyphPerPrimitiveBuffer = CStructuredBuffer<uint32, 1, 1024>; // TODO: need calculate triangles count for all Glyphs

    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_gpuMeshBuffer{pDevice},
        m_instanceDataBuffer{m_device, "Instance Data "},
        m_instanceIndicesBuffer{m_device, "Instance Indices "},
        m_glyphVertexBuffer{m_device, "Glyph vertexes "},
        m_glyphIndexBuffer{m_device, "Glyph indexes"},
        m_glyphPerPrimitiveBuffer{m_device, "Glyph per primitive"}
    {
    }

    CGpuMeshBuffer& gpuMeshBuffer() noexcept { return m_gpuMeshBuffer; }
    const CGpuMeshBuffer& gpuMeshBuffer() const noexcept { return m_gpuMeshBuffer; }

    InstanceDataBuffer& instanceDataBuffer() noexcept { return m_instanceDataBuffer; }
    const InstanceDataBuffer& instanceDataBuffer() const noexcept { return m_instanceDataBuffer; }

    InstanceIndicesBuffer& instanceIndicesBuffer() noexcept { return m_instanceIndicesBuffer; }
    const InstanceIndicesBuffer& instanceIndicesBuffer() const noexcept { return m_instanceIndicesBuffer; }

    GlyphVertexBuffer& glyphVertexBuffer() noexcept { return m_glyphVertexBuffer; }
    const GlyphVertexBuffer& glyphVertexBuffer() const noexcept { return m_glyphVertexBuffer; }

    GlyphIndexBuffer& glyphIndexBuffer() noexcept { return m_glyphIndexBuffer; }
    const GlyphIndexBuffer& glyphIndexBuffer() const noexcept { return m_glyphIndexBuffer; }

    GlyphPerPrimitiveBuffer& glyphPerPrimitiveBuffer() noexcept { return m_glyphPerPrimitiveBuffer; }
    const GlyphPerPrimitiveBuffer& glyphPerPrimitiveBuffer() const noexcept { return m_glyphPerPrimitiveBuffer; }
  
  private:
    nvrhi::DeviceHandle m_device;

    CGpuMeshBuffer m_gpuMeshBuffer;
    InstanceDataBuffer m_instanceDataBuffer;
    InstanceIndicesBuffer m_instanceIndicesBuffer;

    // Text buffers
    GlyphVertexBuffer m_glyphVertexBuffer;
    GlyphIndexBuffer m_glyphIndexBuffer;
    GlyphPerPrimitiveBuffer m_glyphPerPrimitiveBuffer;
  };
}