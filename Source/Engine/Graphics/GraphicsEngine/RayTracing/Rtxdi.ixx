module;
#include <cstdint>
#include <memory>
#include <Rtxdi/DI/ReSTIRDI.h>
#include <Rtxdi/ImportanceSamplingContext.h>
#include <Rtxdi/LightSampling/RISBufferSegmentAllocator.h>
#include <Rtxdi/RtxdiUtils.h>
export module Engine.Graphics.Rtxdi;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  // What the ReSTIR DI pipeline implies for its resources, in bytes unless noted. The RTXDI library
  // holds no graphics API objects: every buffer and texture it wants is created by the resource layer
  // out of these numbers.
  struct RtxdiResourceSizes
  {
    // One element per light per frame copy; the element layout belongs to the renderer (the light
    // buffer is filled from the scene, the SDK only addresses it by index).
    uint32 lightBufferElementCount = 0;
    uint32 lightIndexMappingBytes  = 0;
    uint32 neighborOffsetBytes     = 0;
    uint32 neighborOffsetCount     = 0;
    uint32 risBufferBytes          = 0;
    uint32 risLightDataBytes       = 0;
    uint32 diReservoirBytes        = 0;
    uint32 localLightPdfWidth      = 0;
    uint32 localLightPdfHeight     = 0;
    uint32 localLightPdfMipLevels  = 0;
  };

  // Owns the RTXDI sampling context - the host half of the library: the light buffer layout, the
  // reservoir addressing, the presampling buffer segmentation and the per pass parameters the shaders
  // read from their constant buffers.
  //
  // Creating the context is coupled to the render resolution and to the light counts, because the SDK
  // fixes the reservoir layout and the PDF sizes at creation; a change in either recreates it. The
  // manager itself is renderer agnostic and never touches graphics API objects.
  export class CRtxdiManager
  {
  public:
    // `localLightCount` covers every light with a position and a finite power (the fixtures today,
    // the emissive mesh triangles later), `infiniteLightCount` covers the sun and the sky dome.
    void initialize(uint32 renderWidth, uint32 renderHeight, uint32 localLightCount, uint32 infiniteLightCount);

    [[nodiscard]] bool valid() const noexcept { return m_context != nullptr; }

    [[nodiscard]] uint32 renderWidth() const noexcept { return m_renderWidth; }
    [[nodiscard]] uint32 renderHeight() const noexcept { return m_renderHeight; }
    [[nodiscard]] uint32 localLightCount() const noexcept { return m_localLightCount; }
    [[nodiscard]] uint32 infiniteLightCount() const noexcept { return m_infiniteLightCount; }

    [[nodiscard]] const RtxdiResourceSizes& resourceSizes() const noexcept { return m_sizes; }

    [[nodiscard]] rtxdi::ImportanceSamplingContext& context() noexcept { return *m_context; }
    [[nodiscard]] const rtxdi::ImportanceSamplingContext& context() const noexcept { return *m_context; }

  private:
    std::unique_ptr<rtxdi::ImportanceSamplingContext> m_context;
    RtxdiResourceSizes m_sizes{};
    uint32 m_renderWidth       = 0;
    uint32 m_renderHeight      = 0;
    uint32 m_localLightCount   = 0;
    uint32 m_infiniteLightCount = 0;
  };
}
