module;
#include <cstdint>
#include <cstddef>
#include <Shared/EngineSettings.h>
// The volume description of the SDK and its packed form the shaders read (see the header for why it is
// expanded inside rtxgi's namespace).
#include "RtxgiVolume.h"
export module Engine.Graphics.Ddgi;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;


namespace gfx
{
  // The root constants the DDGI passes read, a mirror of the SDK's DDGIRootConstants padded to the 32
  // bytes the aligned constant buffer is bound with. The reduction sizes belong to a mode this
  // integration does not run and stay zero.
  export struct DdgiRootConstants
  {
    uint32 volumeIndex;
    uint32 volumeConstantsIndex;
    uint32 volumeResourceIndicesIndex;
    uint32 reductionInputSizeX;
    uint32 reductionInputSizeY;
    uint32 reductionInputSizeZ;
    uint32 padding[2];
  };

  static_assert(sizeof(DdgiRootConstants) == 32, "DdgiRootConstants has to stay 32 bytes to match the shader cbuffer");

  // The stride of the volume buffer the shaders read: the packed description, whose layout is the SDK's
  // business. Exported so the buffer manager sizes its structured buffer from the same number.
  export constexpr uint32 c_ddgiVolumeDescBytes = static_cast<uint32>(sizeof(rtxgi::DDGIVolumeDescGPUPacked));

  // The probe volume the indirect light is traced into, and the constants the three DDGI passes read.
  //
  // The volume belongs to the scene, not to the camera. It is fitted to the scene's bounds once - the
  // bounds the loaded scene reports - and from then on the camera moves through it, so the traced light
  // of a fixed point is a property of that point. Every version that tied the volume to the view had the
  // same defect at a different distance: the hand-over from the traced light back into the environment
  // cube moved through the scene with the camera, the probe grid was re-cut under the view, and anything
  // past the volume's edge was lit like open sky until the volume caught up with it - which read as
  // "the light changes when I move, and objects at a distance flip when I fly to them".
  //
  // Covering a whole scene costs more probes than a box around the view, so the volume is not updated
  // once a frame: it fills on a schedule (a scene-fitted volume of a static scene is a static field)
  // and the DDGI passes skip their dispatches while it does not.
  export class CDdgiManager
  {
  public:
    // Takes the ray count and the blending constants. The volume itself waits for the bounds of a
    // loaded scene: nothing about it is derived from the camera.
    void initialize();

    // The frame's share of the traced indirect light: what the volume hands the shading is scaled by
    // this before it replaces the environment's ambient, and the value travels inside the packed volume
    // description - in the words the SDK reserves and never reads - rather than in a binding of its
    // own. One value is therefore both the shading's multiplication and this integration's switch: zero
    // silences the three passes and the shading's term together, and an A/B needs nothing but this.
    void setIntensity(float intensity);

    // Whether the frame's shading uses the volume and its passes run: the intensity switch is on *and*
    // a scene has been fitted. A volume that has never been placed has no grid to trace, and its
    // two-probe seed would otherwise be traced - and sampled - in the menu.
    [[nodiscard]] bool enabled() const noexcept { return m_intensity > 0.0f && m_placed; }
    [[nodiscard]] float intensity() const noexcept { return m_intensity; }

    // Fits the volume to the scene's world bounds: the grid covers them (its counts are the settings'
    // ceilings, its spacing stretches to span what those ceilings do not fit) and its centre is their
    // centre. Called once a frame with the same bounds it does nothing; returns true when the fit moved
    // the grid, which is when the caller has to refresh the resources sized from it.
    bool placeVolume(const Vec4& sceneMin, const Vec4& sceneMax);

    // Opens a frame: decides whether this frame updates the volume, and whether the shading may use it.
    // The atlases are read by the same frame the passes fill them from - the shading runs after them -
    // so a frame that updates is also the first frame the term may stand in for the cube. The frame's
    // sun is what the probes trace, so a sun the volume has not seen yet is an update of its own: a
    // scene, a mode or a time of day that moved it reaches the probes in a frame or two, rather than
    // whenever the interval comes round.
    void beginFrame(bool canTrace, const Vec4& sunDirectionAndIntensity);

    [[nodiscard]] bool updating() const noexcept { return m_updating; }

    [[nodiscard]] DdgiRootConstants buildConstants() const noexcept;
    [[nodiscard]] const rtxgi::DDGIVolumeDescGPUPacked& volume() const noexcept { return m_volume; }

    [[nodiscard]] uint32 countsX() const noexcept { return static_cast<uint32>(m_counts.x); }
    [[nodiscard]] uint32 countsY() const noexcept { return static_cast<uint32>(m_counts.y); }
    [[nodiscard]] uint32 countsZ() const noexcept { return static_cast<uint32>(m_counts.z); }
    [[nodiscard]] uint32 probeCount() const noexcept { return static_cast<uint32>(m_counts.x * m_counts.y * m_counts.z); }
    [[nodiscard]] uint32 raysPerProbe() const noexcept { return m_raysPerProbe; }

    // The atlas layouts the resource managers size their textures from: one probe owns an 8x8 block of
    // the irradiance atlas (6x6 texels of data surrounded by the 1 texel border neighbours blend into)
    // and a 16x16 block of the distance atlas. The axes are the SDK's, not the volume's own: it lays a
    // plane of probes out along the atlas width (x) and *height* (z) and puts the remaining axis (y) in
    // the array slices - see DDGIGetProbesPerPlane/DDGIGetProbeTexelCoords/DDGIGetProbeUV, which the
    // blending kernels and the shading both go through. Sizing them the other way around makes the
    // blend write and the sampling read through different mappings, and its out of range ray data
    // reads come back as NaN.
    [[nodiscard]] uint32 irradianceWidth() const noexcept { return static_cast<uint32>(m_counts.x) * c_irradianceTexels; }
    [[nodiscard]] uint32 irradianceHeight() const noexcept { return static_cast<uint32>(m_counts.z) * c_irradianceTexels; }
    [[nodiscard]] uint32 distanceWidth() const noexcept { return static_cast<uint32>(m_counts.x) * c_distanceTexels; }
    [[nodiscard]] uint32 distanceHeight() const noexcept { return static_cast<uint32>(m_counts.z) * c_distanceTexels; }
    [[nodiscard]] uint32 planeCount() const noexcept { return static_cast<uint32>(m_counts.y); }

    // One texel per ray: the rays run along x, the probes of a plane along y (the SDK's
    // DDGIGetRayDataTexelCoords, which is what the probe trace writes through as well).
    [[nodiscard]] uint32 rayDataWidth() const noexcept { return m_raysPerProbe; }
    [[nodiscard]] uint32 rayDataHeight() const noexcept { return static_cast<uint32>(m_counts.x * m_counts.z); }

  private:
    // The texel resolutions of the SDK's blending kernels and of the shaders that sample the atlas.
    static constexpr uint32 c_irradianceTexels = 8;
    static constexpr uint32 c_distanceTexels   = 16;

    // Packs the description into the form the shaders read, with the frame's intensity in the words the
    // SDK reserves and never touches.
    void repackVolume();

    rtxgi::DDGIVolumeDescGPU m_desc{};
    rtxgi::DDGIVolumeDescGPUPacked m_volume{};
    // Whether the volume has been fitted to a scene yet, and whether its atlases have been filled at
    // least once - the second is what the shading's own word in the volume description carries.
    bool m_placed = false;
    bool m_ready  = false;
    // How many of the next updates must land whole instead of blending with what the atlases hold.
    // A fresh set needs two: they were just created, or replaced by a fit that resized them. See the
    // updating branch of beginFrame and repackVolume.
    uint32 m_updatesToCommitWhole = 2;
    // Whether this frame fills the volume, and how many frames ago the last one did.
    bool m_updating           = false;
    uint32 m_framesSinceUpdate = 0;
    // The sun the last update traced, and whether the frames since have shown it a different one.
    Vec4 m_updateSun{};
    bool m_sunMoved = true;
    rtxgi::int3 m_counts{};
    uint32 m_raysPerProbe = 0;
    float m_intensity     = 0.0f;
  };
}
