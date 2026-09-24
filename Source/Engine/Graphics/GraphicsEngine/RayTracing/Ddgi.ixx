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
  // The volume belongs to the scene, not to the camera: it is anchored once, at the camera pose the ray
  // traced path is first entered from, and re-anchored only when the camera has left it. While the view
  // stays inside, the traced light of a fixed point is a property of that point - a volume that followed
  // the camera dragged the boundary between the traced and the environment light through the scene and
  // re-cut the probe grid under the view, so the shading of a fixed point changed while the camera
  // moved. The probes blend with hysteresis, which is safe exactly because they stay where they are.
  export class CDdgiManager
  {
  public:
    // Sizes the volume from the engine settings. The probe grid starts around the origin and is placed
    // by setCameraPosition on the first frame.
    void initialize();

    // The frame's share of the traced indirect light: what the volume hands the shading is scaled by
    // this before it replaces the environment's ambient, and the value travels inside the packed volume
    // description - in the words the SDK reserves and never reads - rather than in a binding of its
    // own. One value is therefore both the shading's multiplication and this integration's switch: zero
    // silences the three passes and the shading's term together, and an A/B needs nothing but this.
    void setIntensity(float intensity);

    [[nodiscard]] bool enabled() const noexcept { return m_intensity > 0.0f; }
    [[nodiscard]] float intensity() const noexcept { return m_intensity; }

    // Anchors the volume to the scene at the given camera position - or anchors it there again when the
    // camera has left it - centred on that position horizontally and on DDGI_VERTICAL_CENTER vertically,
    // with no snapping: a volume that stays put needs no grid alignment, and snapping only exists to
    // keep the probes of a volume that follows the view from changing under it.
    void anchorToScene(const Vec3& cameraPosition);

    [[nodiscard]] DdgiRootConstants buildConstants() const noexcept;
    [[nodiscard]] const rtxgi::DDGIVolumeDescGPUPacked& volume() const noexcept { return m_volume; }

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
    // Whether the volume has been placed in the scene yet: false until the first ray traced frame.
    bool m_anchored = false;
    rtxgi::int3 m_counts{};
    uint32 m_raysPerProbe = 0;
    float m_intensity     = 0.0f;
  };
}
