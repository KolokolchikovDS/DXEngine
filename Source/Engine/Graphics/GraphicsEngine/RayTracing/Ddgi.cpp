module;
#include <cstdint>
#include <cmath>
#include <bit>
#include <Shared/EngineSettings.h>
#include "RtxgiVolume.h"
#include <Core/CheckMacros.h>

module Engine.Graphics.Ddgi;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;


void gfx::CDdgiManager::initialize()
{
  m_counts       = rtxgi::int3{DDGI_PROBE_COUNTS_X, DDGI_PROBE_COUNTS_Y, DDGI_PROBE_COUNTS_Z};
  m_raysPerProbe = DDGI_RAYS_PER_PROBE;

  m_desc = rtxgi::DDGIVolumeDescGPU{};
  // The volume's origin is its centre: the grid is placed around the camera horizontally and around
  // DDGI_VERTICAL_CENTER vertically.
  m_desc.origin                           = rtxgi::float3{0.0f, 0.0f, 0.0f};
  m_desc.rotation                         = rtxgi::float4{0.0f, 0.0f, 0.0f, 1.0f};
  m_desc.probeRayRotation                 = rtxgi::float4{0.0f, 0.0f, 0.0f, 1.0f};
  m_desc.movementType                     = 0; // EDDGIVolumeMovementType::Default: the grid never scrolls
  m_desc.probeSpacing                     = rtxgi::float3{DDGI_PROBE_SPACING, DDGI_PROBE_SPACING, DDGI_PROBE_SPACING};
  m_desc.probeCounts                      = m_counts;
  m_desc.probeNumRays                     = static_cast<int>(m_raysPerProbe);
  m_desc.probeNumIrradianceInteriorTexels = static_cast<int>(c_irradianceTexels) - 2;
  m_desc.probeNumDistanceInteriorTexels   = static_cast<int>(c_distanceTexels) - 2;
  // No hysteresis and no relocation: every frame traces the whole ray set, so the atlas of a frame is
  // that frame's own answer rather than a decayed mixture of the frames before it - which is also what
  // makes a moved grid need no clearing, since nothing of the previous one survives in it.
  m_desc.probeHysteresis                 = 0.0f;
  m_desc.probeMaxRayDistance             = DDGI_MAX_RAY_DISTANCE;
  m_desc.probeNormalBias                 = DDGI_NORMAL_BIAS;
  m_desc.probeViewBias                   = DDGI_VIEW_BIAS;
  m_desc.probeDistanceExponent           = 50.0f;
  m_desc.probeIrradianceEncodingGamma    = 5.0f;
  m_desc.probeIrradianceThreshold        = 0.25f;
  m_desc.probeBrightnessThreshold        = 0.10f;
  m_desc.probeRandomRayBackfaceThreshold = 0.1f;
  m_desc.probeFixedRayBackfaceThreshold  = 0.1f;
  m_desc.probeMinFrontfaceDistance       = 1.0e30f;
  // The pixel formats of the textures the resource managers create for this same volume, as
  // EDDGIVolumeTextureFormat numbers (DDGIVolume.h): the ray data is RGBA32 float and the irradiance
  // atlas RGBA16 float. The distance atlas has no field of its own - the SDK's kernels and its
  // sampling both assume RG16 float for it.
  m_desc.probeRayDataFormat         = 6; // F32x4
  m_desc.probeIrradianceFormat      = 3; // F16x4
  m_desc.probeRelocationEnabled     = false;
  m_desc.probeClassificationEnabled = false;
  m_desc.probeVariabilityEnabled    = false;

  repackVolume();
}

void gfx::CDdgiManager::repackVolume()
{
  m_volume = rtxgi::PackDDGIVolumeDescGPU(m_desc);

  // The description's last words are the SDK's "reserved for future use": neither its host side nor its
  // shaders ever read them, so the frame's intensity rides here. The shading that already reads the
  // description needs no other switch, and the packs the SDK does know leave them alone - they have to
  // be filled here or they keep whatever the struct held.
  m_volume.reserved.x = std::bit_cast<uint32>(m_intensity);
}

void gfx::CDdgiManager::setIntensity(float intensity)
{
  if (intensity == m_intensity)
    return;

  m_intensity = intensity;
  repackVolume();
}

void gfx::CDdgiManager::setCameraPosition(const Vec3& position)
{
  CHECK(m_raysPerProbe != 0)

  // Snapping the grid to whole probe steps is what keeps a probe's world position - and with it the
  // meaning of the atlas texels it owns - while the camera crosses the probe cell it sits in. Only the
  // horizontal axes follow the camera: the vertical centre is fixed, so the covered band does not chase
  // the view up and down and the floor never leaves the full strength part of the volume.
  const float spacing  = m_desc.probeSpacing.x;
  const float snappedX = std::floor(position.x() / spacing) * spacing;
  const float snappedY = std::floor(DDGI_VERTICAL_CENTER / spacing) * spacing;
  const float snappedZ = std::floor(position.z() / spacing) * spacing;

  if (snappedX == m_desc.origin.x && snappedY == m_desc.origin.y && snappedZ == m_desc.origin.z)
    return;

  m_desc.origin = rtxgi::float3{snappedX, snappedY, snappedZ};
  repackVolume();

  // The grid only moves in whole probe steps while the camera crosses them, so this reports the volume
  // walking with the view - a handful of lines per scene traversal - and not a per frame tick.
  logInfo("DDGI volume origin: ", snappedX, ", ", snappedY, ", ", snappedZ);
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
