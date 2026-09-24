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


namespace
{
  // The share of the volume the camera may roam before the volume is anchored again around it: the
  // interior, so it is travelling past the volume's edge - where the traced light has faded out anyway
  // - that moves it, and never a step of the view inside.
  constexpr float c_reanchorInside = 0.9f;
}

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
  // The blend keeps most of each probe's previous frame: every frame traces the whole ray set with new
  // random directions, so the new sample is the same field plus this frame's ray noise, and the history
  // is what averages that noise away. No relocation either - the volume stays where it is put.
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

void gfx::CDdgiManager::anchorToScene(const Vec3& cameraPosition)
{
  CHECK(m_raysPerProbe != 0)

  // The volume is a property of the scene. Once it is placed, the camera moves through it and nothing
  // about the traced light moves with the view; it is anchored again only where the camera has left the
  // volume - where the traced light was fading out anyway. Nothing snaps either: a volume that stays
  // put has no grid to line up with, and snapping only exists to hold the probes of a moving volume in
  // place between its steps.
  const auto  magnitude  = [](float value) { return value < 0.0f ? -value : value; };
  const float halfX      = m_desc.probeSpacing.x * static_cast<float>(m_counts.x - 1) * 0.5f;
  const float halfZ      = m_desc.probeSpacing.z * static_cast<float>(m_counts.z - 1) * 0.5f;
  const bool  stillThere = m_anchored
      && magnitude(cameraPosition.x() - m_desc.origin.x) <= halfX * c_reanchorInside
      && magnitude(cameraPosition.z() - m_desc.origin.z) <= halfZ * c_reanchorInside;
  if (stillThere)
    return;

  m_anchored    = true;
  m_desc.origin = rtxgi::float3{cameraPosition.x(), DDGI_VERTICAL_CENTER, cameraPosition.z()};
  repackVolume();

  // One line per anchoring - the scene load, then a camera that travels past the volume - and not the
  // per probe step tick the following version logged.
  logInfo("DDGI volume anchored at ", m_desc.origin.x, ", ", m_desc.origin.y, ", ", m_desc.origin.z);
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
