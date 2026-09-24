module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.Core.Types;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


export namespace gfx
{
  struct MeshRenderItem
  {
    uint32 lodBufferOffset{};
    uint32 lodsCount{};
    uint32 lod0MeshletsCount{};
    uint32 materialIdx{};
    uint32 shadowLodOffset{};
    uint32 shadowLodCount{};
    Vec4 meshBounds;

    bool operator==(const MeshRenderItem& rhs) const noexcept = default;
  };

  struct RenderFrameCounts
  {
    size_t instanceCount{};
    size_t glyphCount{};
    size_t glyphGroups{};
    size_t debugLinesCount{};
    size_t frameIndex{};
  };

  struct RenderFrameContext
  {
    RenderFrameCounts counts;
    uint32 renderMode = RENDER_MODE_LIT;
    // Lighting path for the frame: the geometry pass stores surfaces and the deferred pass shades
    // them, instead of the geometry pass shading as it draws.
    bool deferredShading = false;
    uint32 cullingFlags = 0;
    bool gpuStatsEnabled = false;
    bool ssaoEnabled = true;
    bool cloudShadowsEnabled = true;
    // The ray traced lighting path: sun shadows come from the traced pass instead of the cascades.
    bool rtShadowsEnabled = false;
    // The traced specular reflections of this frame (see the reflection pass): the shading takes the
    // environment cube's prefiltered specular back out where the pass has a sample.
    bool rtReflectionsEnabled = false;
    // The traced ambient occlusion of this frame (see the RtAO pass).
    bool rtAOEnabled = false;
  // Stated by the bounce pass into the volume description, so the pass never has to trust an earlier
  // pass's write to reach it in the right order.
  float ddgiBounceScale = 1.0f;

    // The resampled direct light of the ray traced path, see the render payload's flag of the same
    // name: the passes it turns on and the shading branch it turns off read this.
    bool rtDiEnabled = false;
    // ReSTIR spatio-temporal reuse for the frame, see the payload flag: false keeps the pass at the
    // pixel's own initial samples.
    bool rtResamplingEnabled = true;
    // The lighting scenario of the frame, see the payload flag of the same name: the day and night
    // modes set it and the debug views leave it alone, so the ray traced light buffer always carries
    // the class of lights the scene is lit by.
    bool nightLighting = false;
    // Set on the frames in which the environment cubemaps still have to be baked from the
    // equirectangular source; the bake passes early out once it is done.
    bool environmentBakePending = false;
    // Set while the atmosphere lookup tables still have to be built. They depend on the
    // atmosphere parameters only (not on the sun), so this is a one shot per run.
    bool atmosphereLutsPending = false;
    // Set while the procedural cloud textures still have to be generated. They hold noise and
    // weather, not an asset, so like the tables above this is a one shot per run.
    bool cloudNoisePending = false;
    // False while the accumulated cloud buffer is empty (the first frame, and every frame after the
    // render size changed): the march blends the new frame into it instead of accumulating.
    bool cloudHistoryValid = false;
    Vec4 debugPanelRect{}; // x, y, w, h in pixels; zero size hides the panel
    nvrhi::IFramebuffer* pFrameBuffer = nullptr;
    // Bound instead of pFrameBuffer while the geometry pass runs in its G-buffer variant: the surface
    // targets and the motion vectors, no scene color.
    nvrhi::IFramebuffer* pGBufferFrameBuffer = nullptr;
    // Bound by the deferred shading pass: the lit scene color and the normal guide, no depth.
    nvrhi::IFramebuffer* pShadingFrameBuffer = nullptr;
    nvrhi::IFramebuffer* pPresentFrameBuffer = nullptr;
    Vec2 jitterOffset;
    Matrix renderView;
    Matrix renderProj;
    Matrix prevRenderViewProj;
    nvrhi::DeviceHandle device;
  };
}