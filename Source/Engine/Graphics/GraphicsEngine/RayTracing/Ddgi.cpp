module;
#include <cstdint>
#include <cmath>
#include <bit>
#include <algorithm>
#include <Shared/EngineSettings.h>
#include "RtxgiVolume.h"
#include <Core/CheckMacros.h>

module Engine.Graphics.Ddgi;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;


namespace
{
  // The fewest frames between two updates that a moved sun may force: a time of day changes the sun on
  // every frame, and one trace per frame of that is exactly the cost the update schedule exists to avoid.
  constexpr uint32 c_sunUpdateSpacing = 8;
}

void gfx::CDdgiManager::initialize()
{
  m_raysPerProbe = DDGI_RAYS_PER_PROBE;
  // The grid waits for a scene. The counts stay at the smallest grid the atlases can be built from until
  // the first scene reports its bounds, and placeVolume replaces them with the fit.
  m_counts       = rtxgi::int3{2, 2, 2};

  m_desc = rtxgi::DDGIVolumeDescGPU{};
  // The volume's origin is its centre: placeVolume puts it at the centre of the scene's bounds.
  m_desc.origin                           = rtxgi::float3{0.0f, 0.0f, 0.0f};
  m_desc.rotation                         = rtxgi::float4{0.0f, 0.0f, 0.0f, 1.0f};
  m_desc.probeRayRotation                 = rtxgi::float4{0.0f, 0.0f, 0.0f, 1.0f};
  m_desc.movementType                     = 0; // EDDGIVolumeMovementType::Default: the grid never scrolls
  m_desc.probeSpacing                     = rtxgi::float3{DDGI_PROBE_SPACING, DDGI_PROBE_SPACING, DDGI_PROBE_SPACING};
  m_desc.probeCounts                      = m_counts;
  m_desc.probeNumRays                     = static_cast<int>(m_raysPerProbe);
  m_desc.probeNumIrradianceInteriorTexels = static_cast<int>(c_irradianceTexels) - 2;
  m_desc.probeNumDistanceInteriorTexels   = static_cast<int>(c_distanceTexels) - 2;
  // The blend keeps half of each probe's previous update. The volume is not traced once a frame but on
  // a schedule, and each update is a full ray set of the probe's own position, so the hysteresis is not
  // what makes the estimate - it only shapes how an update that did change (a sun or a sky that moved)
  // arrives. The kernel lowers it on its own where a change is large, and drops it where a probe was
  // black, which is what makes the first update of a fresh volume land at once. No relocation either:
  // the volume is fitted to the scene and stays where it is put.
  m_desc.probeHysteresis                 = DDGI_HYSTERESIS;
  m_desc.probeMaxRayDistance             = DDGI_MAX_RAY_DISTANCE;
  m_desc.probeNormalBias                 = DDGI_NORMAL_BIAS;
  m_desc.probeViewBias                   = DDGI_VIEW_BIAS;
  m_desc.probeDistanceExponent           = 50.0f;
  m_desc.probeIrradianceEncodingGamma    = 5.0f;
  m_desc.probeIrradianceThreshold        = 0.25f;
  m_desc.probeBrightnessThreshold        = 0.10f;
  m_desc.probeRandomRayBackfaceThreshold = 0.1f;
  m_desc.probeFixedRayBackfaceThreshold  = 0.1f;
  // Probes sit on a regular grid and geometry does not: a share of them lands inside walls, and a probe
  // inside a wall samples the wall's inside. Relocation moves those out along the backface their own
  // fixed rays found, classification marks them (and the ones too far from any surface to matter)
  // inactive so neither the blending nor the shading uses them, and the offset travels through the
  // probe data texture into every later read of a probe's world position. One metre is the SDK's own
  // default distance to a front face below which a probe counts as too close to geometry.
  m_desc.probeMinFrontfaceDistance       = 1.0f;
  m_desc.probeRelocationEnabled          = true;
  m_desc.probeClassificationEnabled      = true;
  // The pixel formats of the textures the resource managers create for this same volume, as
  // EDDGIVolumeTextureFormat numbers (DDGIVolume.h): the ray data is RGBA32 float and the irradiance
  // atlas RGBA16 float. The distance atlas has no field of its own - the SDK's kernels and its
  // sampling both assume RG16 float for it.
  m_desc.probeRayDataFormat         = 6; // F32x4
  m_desc.probeIrradianceFormat      = 3; // F16x4
  // The variability measure drives an adaptive hysteresis the SDK's sample uses for a light that moves
  // every frame; this integration fills the volume on a schedule instead, so it stays off.
  m_desc.probeVariabilityEnabled    = false;

  repackVolume();
}

void gfx::CDdgiManager::repackVolume()
{
  // What the blend keeps of a probe's previous value. The kernel drops the hysteresis by itself only
  // for a probe that was exactly black, and a texture that was never written is anything but black:
  // the fresh atlases of a volume that has just been fitted would mix their undefined content in at
  // nine tenths, the probes would land at a tenth of the light they traced, and the volume would then
  // climb out of it by that same share per fill - one interval at a time, minutes of a scene getting
  // brighter every few seconds, with nothing else in the frame changing. A set with no history keeps
  // none: its first update commits whole.
  m_desc.probeHysteresis = (m_updatesToCommitWhole > 0) ? 0.0f : DDGI_HYSTERESIS;

  m_volume = rtxgi::PackDDGIVolumeDescGPU(m_desc);

  // The description's last words are the SDK's "reserved for future use": neither its host side nor its
  // shaders ever read them, so the frame's intensity rides here. The shading that already reads the
  // description needs no other switch, and the packs the SDK does know leave them alone - they have to
  // be filled here or they keep whatever the struct held.
  m_volume.reserved.x = std::bit_cast<uint32>(m_intensity);
  // The second word says whether the atlases have been filled at least once: the shading samples them
  // from the frame of the first update on, and holds the cube's light until then.
  m_volume.reserved.y = std::bit_cast<uint32>(m_ready ? 1.0f : 0.0f);
}

void gfx::CDdgiManager::setIntensity(float intensity)
{
  if (intensity == m_intensity)
    return;

  m_intensity = intensity;
  repackVolume();
}

bool gfx::CDdgiManager::placeVolume(const Vec4& sceneMin, const Vec4& sceneMax)
{
  CHECK(m_raysPerProbe != 0)

  // The fit, and with it the whole reason a fixed point's shading no longer depends on the camera. The
  // bounds grow by a margin so surfaces on the scene's own edge still have probes around them, and the
  // grid is the density the settings ask for - but the cap on the probe count is a cap *on the count*,
  // not on the spacing: a scene a cap cannot span in the asked-for step keeps the step and covers what
  // the cap reaches, centred on the scene, instead of stretching the spacing to reach the rest. What
  // the stretched fit bought was coverage at the cost of the only thing the probes are for: at six
  // metres a probe no longer stands for what surrounds it, a share of them lands inside walls, and one
  // wrong probe darkens everything inside its radius - near a contact the grid cannot represent, and
  // far a blotch on a facade that has nothing there. What the volume does not reach the environment
  // cubes already light, and the hand-over between the two is the SDK's own blend across the volume's
  // outermost probe (see the shading), so a smaller volume costs no seam - only less of the scene lit
  // by its own probes.
  const float margin = DDGI_BOUNDS_MARGIN;
  const Vec3  min{sceneMin.x() - margin, sceneMin.y() - margin, sceneMin.z() - margin};
  const Vec3  max{sceneMax.x() + margin, sceneMax.y() + margin, sceneMax.z() + margin};
  const Vec3  extent = max - min;

  // Per axis, because one axis running out of budget says nothing about the others: a scene ten times
  // wider than it is tall has to keep the density in x and z, while in y the same budget spreads over
  // every metre the scene has - and a y axis that instead keeps a fixed step reaches *past* the scene,
  // which puts a layer of probes under the floor. Those probes see the ground's own underside, they
  // are the darkest thing in the volume, and the trilinear sampling of a surface just above the floor
  // reads them. So: an axis the cap can span is spread over that axis of the scene exactly; one it
  // cannot keeps the density and covers what the cap reaches, centred on the scene.
  const auto axisFit = [](float axisExtent, float spacing, int32 ceiling, int32& count, float& step)
  {
    const int32 want  = std::max(2, static_cast<int32>(std::ceil(axisExtent / spacing)) + 1);
    const bool  spans = want <= ceiling;
    count = spans ? want : ceiling;
    step  = spans ? axisExtent / static_cast<float>(count - 1) : spacing;
  };
  rtxgi::int3   counts{};
  rtxgi::float3 spacing{};
  axisFit(extent.x(), DDGI_PROBE_SPACING, static_cast<int32>(DDGI_PROBE_COUNT_MAX_X), counts.x, spacing.x);
  axisFit(extent.y(), DDGI_PROBE_SPACING, static_cast<int32>(DDGI_PROBE_COUNT_MAX_Y), counts.y, spacing.y);
  axisFit(extent.z(), DDGI_PROBE_SPACING, static_cast<int32>(DDGI_PROBE_COUNT_MAX_Z), counts.z, spacing.z);
  const bool fits = counts.x == std::max(2, static_cast<int32>(std::ceil(extent.x() / DDGI_PROBE_SPACING)) + 1) &&
                    counts.y == std::max(2, static_cast<int32>(std::ceil(extent.y() / DDGI_PROBE_SPACING)) + 1) &&
                    counts.z == std::max(2, static_cast<int32>(std::ceil(extent.z() / DDGI_PROBE_SPACING)) + 1);
  const rtxgi::float3 origin{(min.x() + max.x()) * 0.5f, (min.y() + max.y()) * 0.5f, (min.z() + max.z()) * 0.5f};

  const auto close = [](float a, float b) { return std::abs(a - b) <= 1.0e-3f; };
  const bool same  = m_placed && counts.x == m_counts.x && counts.y == m_counts.y && counts.z == m_counts.z
      && close(spacing.x, m_desc.probeSpacing.x) && close(spacing.y, m_desc.probeSpacing.y) && close(spacing.z, m_desc.probeSpacing.z)
      && close(origin.x, m_desc.origin.x) && close(origin.y, m_desc.origin.y) && close(origin.z, m_desc.origin.z);
  if (same)
    return false;

  const bool atlasesChanged = counts.x != m_counts.x || counts.y != m_counts.y || counts.z != m_counts.z;

  m_counts            = counts;
  m_desc.probeCounts  = counts;
  m_desc.probeSpacing = spacing;
  m_desc.origin       = origin;
  m_placed            = true;
  // The atlases of a scene the volume has just been fitted to hold another scene's probes, so the
  // shading keeps the cube until the first update of this fit has filled them.
  m_ready             = false;
  m_updatesToCommitWhole = 4;
  m_framesSinceUpdate = DDGI_UPDATE_INTERVAL_FRAMES;
  m_sunMoved          = true;
  repackVolume();

  logInfo("DDGI volume: ",
          fits ? "covers the scene" : "is capped by the probe budget and covers its centre",
          ", ",
          static_cast<float>(counts.x - 1) * spacing.x,
          " x ",
          static_cast<float>(counts.y - 1) * spacing.y,
          " x ",
          static_cast<float>(counts.z - 1) * spacing.z,
          " m of the scene's ",
          extent.x(),
          " x ",
          extent.y(),
          " x ",
          extent.z(),
          " m");
  logInfo("DDGI volume fitted to the scene: ",
          counts.x,
          " x ",
          counts.y,
          " x ",
          counts.z,
          " probes at ",
          spacing.x,
          ", ",
          spacing.y,
          ", ",
          spacing.z,
          " metres, centred on ",
          origin.x,
          ", ",
          origin.y,
          ", ",
          origin.z);

  return atlasesChanged;
}

void gfx::CDdgiManager::beginFrame(bool canTrace, const Vec4& sunDirectionAndIntensity)
{
  if (!canTrace || !enabled())
  {
    // Nothing traces the volume this frame. Its atlases keep what the last update left in them, and the
    // next frame that can trace picks the schedule up with an update of its own.
    m_updating          = false;
    m_framesSinceUpdate = DDGI_UPDATE_INTERVAL_FRAMES;
    m_sunMoved          = true;
    return;
  }

  // The sun is the light the probes trace: a frame that reports a different one than the last update
  // consumed is owed an update. It is not owed at once - a time of day moves the sun every frame, and a
  // full trace on every frame of that would be the cost this whole schedule exists to avoid - so the
  // debt is paid on the first frame that is c_sunUpdateSpacing away from the last update.
  const auto different = [](const Vec4& a, const Vec4& b)
  {
    const float d = std::abs(a.x() - b.x()) + std::abs(a.y() - b.y()) + std::abs(a.z() - b.z()) + std::abs(a.w() - b.w());
    return d > 1.0e-3f;
  };
  if (different(sunDirectionAndIntensity, m_updateSun))
    m_sunMoved = true;

  m_updating = (m_framesSinceUpdate >= DDGI_UPDATE_INTERVAL_FRAMES)
      || (m_sunMoved && m_framesSinceUpdate >= c_sunUpdateSpacing);
  m_framesSinceUpdate = m_updating ? 0u : m_framesSinceUpdate + 1u;

  if (m_updating)
  {
    // The frame that updates fills the atlases early in its own pass order and the shading reads them
    // later in the same frame, so this is the frame the term may stand in for the cube from.
    m_ready     = true;
    m_sunMoved  = false;
    m_updateSun = sunDirectionAndIntensity;
    // A fresh set takes two updates before its content is worth keeping, and both land whole. The
    // first traces from the probe grid, which with a three metre spacing puts a share of the probes
    // inside walls - and a probe inside a wall shoots at its backfaces and finds no light, so that
    // update is dark where it should not be. The rays of that same update are what the relocation
    // reads, so the second update traces from the relocated positions and is the first whose content
    // is true. It is owed at once, not one interval later: until it lands the volume is dark, and the
    // earlier blend then took a share per interval to climb out of a darkness that was never real.
    if (m_updatesToCommitWhole > 0)
    {
      if (m_updatesToCommitWhole == 2)
        logInfo("DDGI volume: a fresh atlas set commits four updates whole, so the bounces it feeds itself settle before the interval takes over");
      --m_updatesToCommitWhole;
      if (m_updatesToCommitWhole > 0)
        m_framesSinceUpdate = DDGI_UPDATE_INTERVAL_FRAMES;
    }
    // The description the passes of this frame read was packed before this branch and still carries
    // the whole-commit value - the upload lags a frame - which is exactly the frame that has to
    // commit. Repacking here puts the blend back on its normal share from the frame after the last
    // committing one.
    repackVolume();
  }
}

gfx::DdgiRootConstants gfx::CDdgiManager::buildConstants() const noexcept
{
  DdgiRootConstants constants{};
  // One volume, bound directly rather than through an index buffer: every index the shaders read
  // addresses element zero of the buffer the pass bound.
  constants.volumeIndex                = 0;
  constants.volumeConstantsIndex       = 0;
  constants.volumeResourceIndicesIndex = 0;
  return constants;
}
