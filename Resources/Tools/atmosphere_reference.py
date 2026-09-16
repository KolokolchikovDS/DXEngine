"""Independent CPU reference for the DXEngine atmosphere model.

Mirrors Source/Shaders/Include/Atmosphere.hlsli in numpy: the same lookup table
parameterisation, the same ray marching and the same multiple scattering approximation, so the
GPU tables and the rendered sky can be checked against numbers that come from a completely
different implementation. Constants are parsed from EngineSettings.h, so the two cannot drift.

Usage:
  python atmosphere_reference.py           # transmittance / multiple scattering probes
  python atmosphere_reference.py --sky     # + sky radiance probes
"""

from __future__ import annotations

import argparse
import math
import re
from pathlib import Path

import numpy as np

SETTINGS_RELATIVE = Path("Source/Engine/Foundation/Shared/EngineSettings.h")


def find_settings() -> Path:
  start = Path(__file__).resolve().parent
  for parent in (start, *start.parents):
    candidate = parent / SETTINGS_RELATIVE
    if candidate.is_file():
      return candidate
  raise FileNotFoundError(f"{SETTINGS_RELATIVE} not found above {start}")


def load_settings(path: Path) -> dict[str, float]:
  text = path.read_text(encoding="utf-8", errors="ignore")
  values: dict[str, float] = {}
  for name, raw in re.findall(r"#define\s+([A-Z0-9_]+)\s+(-?[\w.]+f?)", text):
    if name.startswith("ATMOSPHERE_"):
      values[name] = float(raw.rstrip("f"))
  return values


S = load_settings(find_settings())

# EngineSettings values the frame probes need (world space, meters).
FULL_SETTINGS = {}
_full_text = find_settings().read_text(encoding="utf-8", errors="ignore")
for _name, _raw in re.findall(r"#define\s+([A-Z0-9_]+)\s+(-?[\w.]+f?)", _full_text):
  FULL_SETTINGS[_name] = float(_raw.rstrip("f"))
SUNRISE_HOUR = FULL_SETTINGS["SUN_SUNRISE_HOUR"]
SUNSET_HOUR = FULL_SETTINGS["SUN_SUNSET_HOUR"]
MAX_ELEVATION_DEGREES = FULL_SETTINGS["SUN_MAX_ELEVATION_DEGREES"]
RISE_AZIMUTH_DEGREES = FULL_SETTINGS["SUN_RISE_AZIMUTH_DEGREES"]
LUMA_WEIGHTS = np.array([0.2126, 0.7152, 0.0722])
CAMERA_ALTITUDE_KM = FULL_SETTINGS["CAMERA_START_POS_Y"] * 0.001

BOTTOM_RADIUS = S["ATMOSPHERE_BOTTOM_RADIUS_KM"]
TOP_RADIUS = S["ATMOSPHERE_TOP_RADIUS_KM"]
RAYLEIGH_SCALE_HEIGHT = S["ATMOSPHERE_RAYLEIGH_SCALE_HEIGHT_KM"]
RAYLEIGH_SCATTERING = np.array([
    S["ATMOSPHERE_RAYLEIGH_SCATTERING_R"],
    S["ATMOSPHERE_RAYLEIGH_SCATTERING_G"],
    S["ATMOSPHERE_RAYLEIGH_SCATTERING_B"],
])
MIE_SCALE_HEIGHT = S["ATMOSPHERE_MIE_SCALE_HEIGHT_KM"]
MIE_SCATTERING = S["ATMOSPHERE_MIE_SCATTERING"]
MIE_ABSORPTION = S["ATMOSPHERE_MIE_ABSORPTION"]
MIE_PHASE_G = S["ATMOSPHERE_MIE_PHASE_G"]
OZONE_ABSORPTION = np.array([
    S["ATMOSPHERE_OZONE_ABSORPTION_R"],
    S["ATMOSPHERE_OZONE_ABSORPTION_G"],
    S["ATMOSPHERE_OZONE_ABSORPTION_B"],
])
OZONE_CENTER = S["ATMOSPHERE_OZONE_CENTER_KM"]
OZONE_WIDTH = S["ATMOSPHERE_OZONE_WIDTH_KM"]
GROUND_ALBEDO = S["ATMOSPHERE_GROUND_ALBEDO"]
MAX_DISTANCE = S["ATMOSPHERE_MAX_DISTANCE_KM"]
PLANET_RADIUS_OFFSET = S["ATMOSPHERE_PLANET_RADIUS_OFFSET_KM"]
SAMPLE_SEGMENT = S["ATMOSPHERE_SAMPLE_SEGMENT"]

TRANSMITTANCE_WIDTH = int(S["ATMOSPHERE_TRANSMITTANCE_LUT_WIDTH"])
TRANSMITTANCE_HEIGHT = int(S["ATMOSPHERE_TRANSMITTANCE_LUT_HEIGHT"])
TRANSMITTANCE_SAMPLES = int(S["ATMOSPHERE_TRANSMITTANCE_SAMPLES"])
MULTI_SCATTERING_SIZE = int(S["ATMOSPHERE_MULTI_SCATTERING_LUT_SIZE"])
MULTI_SCATTERING_SAMPLES = int(S["ATMOSPHERE_MULTI_SCATTERING_SAMPLES"])
MULTI_SCATTERING_SQRT_DIRECTIONS = int(S["ATMOSPHERE_MULTI_SCATTERING_SQRT_DIRECTIONS"])
MULTI_SCATTERING_DIRECTIONS = MULTI_SCATTERING_SQRT_DIRECTIONS * MULTI_SCATTERING_SQRT_DIRECTIONS
MULTI_SCATTERING_CLAMP = S["ATMOSPHERE_MULTI_SCATTERING_SERIES_CLAMP"]
MULTI_SCATTERING_SCALE = S["ATMOSPHERE_MULTI_SCATTERING_SCALE"]
SKY_VIEW_WIDTH = int(S["ATMOSPHERE_SKY_VIEW_LUT_WIDTH"])
SKY_VIEW_HEIGHT = int(S["ATMOSPHERE_SKY_VIEW_LUT_HEIGHT"])
MARCH_MIN_SAMPLES = int(S["ATMOSPHERE_MARCH_MIN_SAMPLES"])
MARCH_MAX_SAMPLES = int(S["ATMOSPHERE_MARCH_MAX_SAMPLES"])
AERIAL_SLICES = int(S["ATMOSPHERE_AERIAL_PERSPECTIVE_SIZE"])
AERIAL_DISTANCE_KM = S["ATMOSPHERE_AERIAL_PERSPECTIVE_DISTANCE_KM"]

PI = math.pi


# --------------------------------------------------------------------- medium -------------


def sample_medium(altitude: np.ndarray) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
  """(rayleigh scattering, mie scattering, extinction) at the given altitudes in km."""
  rayleigh_density = np.exp(-altitude / RAYLEIGH_SCALE_HEIGHT)[..., None]
  mie_density = np.exp(-altitude / MIE_SCALE_HEIGHT)[..., None]
  ozone_density = np.clip(1.0 - np.abs(altitude - OZONE_CENTER) / OZONE_WIDTH, 0.0, 1.0)[..., None]

  rayleigh_scattering = rayleigh_density * RAYLEIGH_SCATTERING
  mie_scattering = mie_density * MIE_SCATTERING
  extinction = rayleigh_scattering + mie_scattering + mie_density * MIE_ABSORPTION + ozone_density * OZONE_ABSORPTION
  return rayleigh_scattering, mie_scattering, extinction


def ray_sphere_nearest(origin: np.ndarray, direction: np.ndarray, radius: float) -> np.ndarray:
  """Distance to the nearest intersection with a sphere centred at the origin, -1 when missed."""
  b = 2.0 * np.sum(direction * origin, axis=-1)
  c = np.sum(origin * origin, axis=-1) - radius * radius
  discriminant = b * b - 4.0 * c
  root = np.sqrt(np.maximum(discriminant, 0.0))
  near = (-b - root) / 2.0
  far = (-b + root) / 2.0
  hits = (near >= 0.0) | (far >= 0.0)
  nearest = np.where(hits, np.where(near < 0.0, np.maximum(far, 0.0), np.maximum(near, 0.0)), -1.0)
  return np.where(discriminant < 0.0, -1.0, nearest)


def march_distance(origin: np.ndarray, direction: np.ndarray) -> np.ndarray:
  ground = ray_sphere_nearest(origin, direction, BOTTOM_RADIUS)
  atmosphere = ray_sphere_nearest(origin, direction, TOP_RADIUS)
  clipped = np.where(ground >= 0.0, np.minimum(ground, atmosphere), atmosphere)
  return np.minimum(np.where(atmosphere < 0.0, 0.0, clipped), MAX_DISTANCE)


# ---------------------------------------------------------------- lookup tables -----------


def lut_transmittance_to_uv(view_height: np.ndarray, view_zenith_cos: np.ndarray) -> np.ndarray:
  atmosphere_height = math.sqrt(TOP_RADIUS * TOP_RADIUS - BOTTOM_RADIUS * BOTTOM_RADIUS)
  radius = np.sqrt(np.maximum(view_height * view_height - BOTTOM_RADIUS * BOTTOM_RADIUS, 0.0))
  discriminant = view_height * view_height * (view_zenith_cos * view_zenith_cos - 1.0) + TOP_RADIUS * TOP_RADIUS
  distance_to_top = np.maximum(-view_height * view_zenith_cos + np.sqrt(np.maximum(discriminant, 0.0)), 0.0)
  distance_min = TOP_RADIUS - view_height
  distance_max = radius + atmosphere_height
  x = (distance_to_top - distance_min) / (distance_max - distance_min)
  return np.stack([x, radius / atmosphere_height], axis=-1)


def uv_to_lut_transmittance(uv: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
  atmosphere_height = math.sqrt(TOP_RADIUS * TOP_RADIUS - BOTTOM_RADIUS * BOTTOM_RADIUS)
  radius = atmosphere_height * uv[..., 1]
  view_height = np.sqrt(radius * radius + BOTTOM_RADIUS * BOTTOM_RADIUS)
  distance_min = TOP_RADIUS - view_height
  distance_max = radius + atmosphere_height
  distance = distance_min + uv[..., 0] * (distance_max - distance_min)
  view_zenith_cos = (atmosphere_height**2 - radius * radius - distance * distance) / (2.0 * view_height * distance)
  return view_height, np.clip(view_zenith_cos, -1.0, 1.0)


def integrate_optical_depth(planet_position: np.ndarray, ray_direction: np.ndarray, samples: int) -> np.ndarray:
  total = march_distance(planet_position, ray_direction)
  optical_depth = np.zeros(planet_position.shape[:-1] + (3,))
  previous = np.zeros(planet_position.shape[:-1])
  for step in range(samples):
    distance = total * (step + SAMPLE_SEGMENT) / samples
    step_length = distance - previous
    previous = distance
    position = planet_position + distance[..., None] * ray_direction
    radius = np.linalg.norm(position, axis=-1)
    _, _, extinction = sample_medium(radius - BOTTOM_RADIUS)
    optical_depth += extinction * step_length[..., None]
  return optical_depth


def bilinear(lut: np.ndarray, u: np.ndarray, v: np.ndarray) -> np.ndarray:
  """Bilinear sample of a (width, height) table, values outside [0,1] clamped to the border."""
  u = np.clip(u, 0.0, 1.0) * (lut.shape[0] - 1)
  v = np.clip(v, 0.0, 1.0) * (lut.shape[1] - 1)
  u0, v0 = np.floor(u).astype(int), np.floor(v).astype(int)
  u1, v1 = np.minimum(u0 + 1, lut.shape[0] - 1), np.minimum(v0 + 1, lut.shape[1] - 1)
  fu, fv = (u - u0)[..., None], (v - v0)[..., None]
  return (lut[u0, v0] * (1 - fu) + lut[u1, v0] * fu) * (1 - fv) + (lut[u0, v1] * (1 - fu) + lut[u1, v1] * fu) * fv


def sample_transmittance_lut(lut: np.ndarray, view_height: np.ndarray, view_zenith_cos: np.ndarray) -> np.ndarray:
  uv = lut_transmittance_to_uv(view_height, view_zenith_cos)
  return bilinear(lut, uv[..., 0], uv[..., 1])


def build_transmittance_lut() -> np.ndarray:
  grid = np.stack(
      np.meshgrid(np.arange(TRANSMITTANCE_WIDTH), np.arange(TRANSMITTANCE_HEIGHT), indexing="ij"), axis=-1
  ).astype(float)
  uv = (grid + 0.5) / np.array([TRANSMITTANCE_WIDTH, TRANSMITTANCE_HEIGHT])
  view_height, view_zenith_cos = uv_to_lut_transmittance(uv)

  position = np.zeros(uv.shape[:-1] + (3,))
  position[..., 1] = view_height
  direction = np.zeros_like(position)
  direction[..., 0] = np.sqrt(np.maximum(1.0 - view_zenith_cos * view_zenith_cos, 0.0))
  direction[..., 1] = view_zenith_cos

  return np.exp(-integrate_optical_depth(position, direction, TRANSMITTANCE_SAMPLES))


def from_unit_to_sub_uvs(u: np.ndarray, resolution: int) -> np.ndarray:
  return (u + 0.5 / resolution) * (resolution / (resolution + 1.0))


def from_sub_uvs_to_unit(u: np.ndarray, resolution: int) -> np.ndarray:
  return (u - 0.5 / resolution) * (resolution / (resolution - 1.0))


def sample_multiple_scattering(lut: np.ndarray, altitude: np.ndarray, sun_zenith_cos: np.ndarray) -> np.ndarray:
  u = from_unit_to_sub_uvs(np.clip(sun_zenith_cos * 0.5 + 0.5, 0.0, 1.0), MULTI_SCATTERING_SIZE)
  v = from_unit_to_sub_uvs(np.clip(altitude / (TOP_RADIUS - BOTTOM_RADIUS), 0.0, 1.0), MULTI_SCATTERING_SIZE)
  return bilinear(lut, u, v)


def build_multiple_scattering_lut(transmittance: np.ndarray) -> np.ndarray:
  grid = np.stack(
      np.meshgrid(np.arange(MULTI_SCATTERING_SIZE), np.arange(MULTI_SCATTERING_SIZE), indexing="ij"), axis=-1
  ).astype(float)
  texel_uv = (grid + 0.5) / MULTI_SCATTERING_SIZE
  uv = np.stack(
      [
        from_sub_uvs_to_unit(texel_uv[..., 0], MULTI_SCATTERING_SIZE),
        from_sub_uvs_to_unit(texel_uv[..., 1], MULTI_SCATTERING_SIZE),
      ],
      axis=-1,
  )

  sun_zenith_cos = uv[..., 0] * 2.0 - 1.0
  view_height = BOTTOM_RADIUS + np.clip(uv[..., 1] + PLANET_RADIUS_OFFSET, 0.0, 1.0) * (
      TOP_RADIUS - BOTTOM_RADIUS - PLANET_RADIUS_OFFSET
  )

  position = np.zeros(grid.shape[:-1] + (3,))
  position[..., 1] = view_height
  sun_direction = np.zeros_like(position)
  sun_direction[..., 0] = np.sqrt(np.maximum(1.0 - sun_zenith_cos * sun_zenith_cos, 0.0))
  sun_direction[..., 1] = sun_zenith_cos

  weight = 4.0 * PI / MULTI_SCATTERING_DIRECTIONS
  luminance = np.zeros(grid.shape[:-1] + (3,))
  multi_scattering_as_one = np.zeros_like(luminance)

  for azimuth_step in range(MULTI_SCATTERING_SQRT_DIRECTIONS):
    for elevation_step in range(MULTI_SCATTERING_SQRT_DIRECTIONS):
      azimuth = 2.0 * PI * (azimuth_step + 0.5) / MULTI_SCATTERING_SQRT_DIRECTIONS
      elevation_cos = 1.0 - 2.0 * (elevation_step + 0.5) / MULTI_SCATTERING_SQRT_DIRECTIONS
      elevation_sin = math.sqrt(max(0.0, 1.0 - elevation_cos * elevation_cos))

      direction = np.zeros_like(position)
      direction[..., 0] = elevation_sin * math.cos(azimuth)
      direction[..., 1] = elevation_cos
      direction[..., 2] = elevation_sin * math.sin(azimuth)

      sample_luminance, sample_multi, _ = integrate_scattered_luminance(
          position, direction, sun_direction, transmittance, isotropic_phases=True, ground_bounce=True
      )
      luminance += sample_luminance * weight
      multi_scattering_as_one += sample_multi * weight

  multi_scattering_as_one *= 1.0 / (4.0 * PI)
  second_order = luminance * (1.0 / (4.0 * PI))
  series = 1.0 / (1.0 - np.minimum(multi_scattering_as_one, MULTI_SCATTERING_CLAMP))
  return second_order * series * MULTI_SCATTERING_SCALE


# ---------------------------------------------------------------- scattering --------------


def rayleigh_phase(cos_theta: np.ndarray) -> np.ndarray:
  return (3.0 / (16.0 * PI)) * (1.0 + cos_theta * cos_theta)


def cornette_shanks_mie_phase(cos_theta: np.ndarray) -> np.ndarray:
  g = MIE_PHASE_G
  scale = 3.0 / (8.0 * PI) * (1.0 - g * g) / (2.0 + g * g)
  denominator = np.maximum(1.0 + g * g - 2.0 * g * cos_theta, 1e-4)
  return scale * (1.0 + cos_theta * cos_theta) / denominator**1.5


def integrate_scattered_luminance(
    planet_position: np.ndarray,
    ray_direction: np.ndarray,
    sun_direction: np.ndarray,
    transmittance: np.ndarray,
    isotropic_phases: bool,
    ground_bounce: bool,
    multi_scattering: np.ndarray | None = None,
    samples: int = MULTI_SCATTERING_SAMPLES,
    variable_samples: bool = False,
    max_distance: float | None = None,
) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
  """Returns (in-scattered luminance, f_ms numerator, transmittance along the ray)."""
  total = march_distance(planet_position, ray_direction)
  if max_distance is not None:
    total = np.minimum(total, max_distance)
  shape = planet_position.shape[:-1]

  step_count = samples
  variable_steps = float(samples)
  covered = total
  if variable_samples:
    sample_limit = MARCH_MIN_SAMPLES + (MARCH_MAX_SAMPLES - MARCH_MIN_SAMPLES) * np.clip(total * 0.01, 0.0, 1.0)
    variable_steps = np.floor(sample_limit)
    covered = total * variable_steps / sample_limit
    step_count = int(np.max(variable_steps))

  cos_theta = np.sum(sun_direction * ray_direction, axis=-1)
  if isotropic_phases:
    mie_phase_value = np.full(shape, 1.0 / (4.0 * PI))
    rayleigh_phase_value = np.full(shape, 1.0 / (4.0 * PI))
  else:
    mie_phase_value = cornette_shanks_mie_phase(cos_theta)
    rayleigh_phase_value = rayleigh_phase(cos_theta)

  luminance = np.zeros(shape + (3,))
  multi_as_one = np.zeros(shape + (3,))
  throughput = np.ones(shape + (3,))
  previous = np.zeros(shape)

  for step in range(step_count):
    if variable_samples:
      # Rays with fewer steps have already finished; zeroing their step length leaves the rest of
      # their state untouched, exactly like leaving the loop early.
      active = np.where(step < variable_steps, 1.0, 0.0)
      step_start = (step / variable_steps) ** 2 * covered
      step_end = (step + 1) / variable_steps
      step_end = np.where(step_end * step_end > 1.0, total, step_end * step_end * covered)
      distance = step_start + (step_end - step_start) * SAMPLE_SEGMENT
      step_length = (step_end - step_start) * active
    else:
      distance = total * (step + SAMPLE_SEGMENT) / step_count
      step_length = distance - previous
    previous = distance

    sample_position = planet_position + distance[..., None] * ray_direction
    sample_radius = np.linalg.norm(sample_position, axis=-1)
    rayleigh_scattering, mie_scattering, extinction = sample_medium(sample_radius - BOTTOM_RADIUS)
    sample_transmittance = np.exp(-extinction * step_length[..., None])

    up = sample_position / sample_radius[..., None]
    sun_zenith_cos = np.sum(sun_direction * up, axis=-1)
    transmittance_to_sun = sample_transmittance_lut(transmittance, sample_radius, sun_zenith_cos)
    planet_shadow = np.where(ray_sphere_nearest(sample_position, sun_direction, BOTTOM_RADIUS) >= 0.0, 0.0, 1.0)

    multi_scattered = np.zeros(shape + (3,))
    if multi_scattering is not None:
      multi_scattered = sample_multiple_scattering(multi_scattering, sample_radius - BOTTOM_RADIUS, sun_zenith_cos)

    phase_times_scattering = rayleigh_scattering * rayleigh_phase_value[..., None] + mie_scattering * mie_phase_value[
        ..., None
    ]
    in_scattered = planet_shadow[..., None] * transmittance_to_sun * phase_times_scattering + multi_scattered * (
        rayleigh_scattering + mie_scattering
    )

    luminance += throughput * (in_scattered - in_scattered * sample_transmittance) / extinction
    multi_as_one += throughput * ((rayleigh_scattering + mie_scattering) * (1.0 - sample_transmittance)) / extinction
    throughput *= sample_transmittance

  if ground_bounce:
    ground = ray_sphere_nearest(planet_position, ray_direction, BOTTOM_RADIUS)
    hit = ((ground > 0.0) & (ground <= total))[..., None]
    ground_position = planet_position + np.maximum(ground, 0.0)[..., None] * ray_direction
    ground_radius = np.linalg.norm(ground_position, axis=-1)
    ground_up = ground_position / np.maximum(ground_radius, 1e-6)[..., None]
    ground_sun_zenith_cos = np.sum(sun_direction * ground_up, axis=-1)
    transmittance_to_sun = sample_transmittance_lut(transmittance, ground_radius, ground_sun_zenith_cos)
    sun_amount = np.clip(np.sum(ground_up * sun_direction, axis=-1), 0.0, 1.0)
    luminance += hit * transmittance_to_sun * throughput * sun_amount[..., None] * GROUND_ALBEDO / PI

  return luminance, multi_as_one, throughput


# ---------------------------------------------------------------- sky view table -----------


def uv_to_sky_view_lut_params(
    view_height: float, uv: np.ndarray
) -> tuple[np.ndarray, np.ndarray]:
  """Texel coordinate -> (view zenith cosine, cosine to the sun on the horizontal plane)."""
  u = from_sub_uvs_to_unit(uv[..., 0], SKY_VIEW_WIDTH)
  v = from_sub_uvs_to_unit(uv[..., 1], SKY_VIEW_HEIGHT)

  horizon_distance = math.sqrt(max(0.0, view_height * view_height - BOTTOM_RADIUS * BOTTOM_RADIUS))
  horizon_angle = math.acos(horizon_distance / view_height)
  horizon_zenith_angle = PI - horizon_angle

  sky = v < 0.5
  upper_coord = 1.0 - 2.0 * v
  upper_coord = 1.0 - upper_coord * upper_coord
  lower_coord = (2.0 * v - 1.0) ** 2
  view_zenith_cos = np.where(
      sky,
      np.cos(horizon_zenith_angle * upper_coord),
      np.cos(horizon_zenith_angle + horizon_angle * lower_coord),
  )

  light_coord = u * u
  light_view_cos = -(light_coord * 2.0 - 1.0)
  return view_zenith_cos, light_view_cos


def build_sky_view_lut(
    transmittance: np.ndarray, multi_scattering: np.ndarray, camera_altitude_km: float, sun_zenith_cos: float
) -> np.ndarray:
  """The per frame sky table the background pass samples, for one camera altitude and sun."""
  texels = np.stack(
      np.meshgrid(np.arange(SKY_VIEW_WIDTH), np.arange(SKY_VIEW_HEIGHT), indexing="ij"), axis=-1
  ).astype(float)
  texel_uv = (texels + 0.5) / [SKY_VIEW_WIDTH, SKY_VIEW_HEIGHT]
  view_zenith_cos, light_view_cos = uv_to_sky_view_lut_params(camera_altitude_km + BOTTOM_RADIUS, texel_uv)

  # Rays in the table's own frame: up along +Y, sun in the X-Y plane.
  view_zenith_sin = np.sqrt(np.maximum(1.0 - view_zenith_cos * view_zenith_cos, 0.0))
  light_view_sin = np.sqrt(np.maximum(1.0 - light_view_cos * light_view_cos, 0.0))
  direction = np.stack([view_zenith_sin * light_view_cos, view_zenith_cos, view_zenith_sin * light_view_sin], axis=-1)

  position = np.zeros((SKY_VIEW_WIDTH, SKY_VIEW_HEIGHT, 3))
  position[..., 1] = camera_altitude_km + BOTTOM_RADIUS
  sun = np.zeros_like(position)
  sun[..., 0] = math.sqrt(max(0.0, 1.0 - sun_zenith_cos * sun_zenith_cos))
  sun[..., 1] = sun_zenith_cos

  luminance, _, _ = integrate_scattered_luminance(
      position,
      direction,
      sun,
      transmittance,
      isotropic_phases=False,
      ground_bounce=False,
      multi_scattering=multi_scattering,
      samples=MULTI_SCATTERING_SAMPLES,
      variable_samples=True,
  )
  return luminance


# ------------------------------------------------------------ aerial perspective ----------


def froxel_distance_km(slice_index: int, distance_km: float = AERIAL_DISTANCE_KM, slices: int = AERIAL_SLICES) -> float:
  """Distance of a froxel: the slices are distributed quadratically, this inverts the build."""
  return ((slice_index + 0.5) / slices) ** 2 * distance_km


def aerial_perspective_probe(
    transmittance: np.ndarray,
    multi_scattering: np.ndarray,
    camera_altitude_km: float,
    direction: np.ndarray,
    sun: np.ndarray,
    slice_indices: tuple[int, ...],
) -> list[tuple[float, np.ndarray, float]]:
  """(distance, in-scattered luminance, transmittance) up to the given froxel slices."""
  position = np.array([0.0, camera_altitude_km + BOTTOM_RADIUS, 0.0])
  results = []
  for slice_index in slice_indices:
    distance = froxel_distance_km(slice_index)
    luminance, _, throughput = integrate_scattered_luminance(
        position,
        direction,
        sun,
        transmittance,
        isotropic_phases=False,
        ground_bounce=False,
        multi_scattering=multi_scattering,
        samples=max(1, (slice_index + 1) * 2),
        max_distance=distance,
    )
    results.append((distance, luminance, float(np.mean(throughput))))
  return results


# ---------------------------------------------------------------- environment -------------


_SKY_VIEW_CACHE: dict[tuple[float, float], np.ndarray] = {}


def build_sky_view_lut_cache(
    transmittance_lut: np.ndarray, multi_scattering_lut: np.ndarray, camera_altitude_km: float, sun: np.ndarray
) -> np.ndarray:
  """The table only depends on the altitude and the sun's zenith angle; building it is the slow
  part, so probes that walk many directions share one."""
  key = (round(camera_altitude_km, 6), round(float(np.arcsin(np.clip(sun[1], -1.0, 1.0))), 6))
  if key not in _SKY_VIEW_CACHE:
    _SKY_VIEW_CACHE[key] = build_sky_view_lut(
        transmittance_lut, multi_scattering_lut, camera_altitude_km, float(np.clip(sun[1], -1.0, 1.0))
    )
  return _SKY_VIEW_CACHE[key]


def sample_sky_view_table(
    sky_view: np.ndarray, camera_altitude_km: float, direction: np.ndarray, sun: np.ndarray
) -> np.ndarray:
  """Evaluate the table for a world space direction, the way SkyBackground.hlsl does. `sun` only
  fixes the azimuth the table was built for and is used to rebuild the light on the fly."""
  up = np.array([0.0, 1.0, 0.0])
  view_zenith_cos = float(np.dot(direction, up))

  side = np.cross(up, direction)
  side_length = float(np.linalg.norm(side))
  side = side / side_length if side_length > 1e-5 else np.array([1.0, 0.0, 0.0])
  forward = np.cross(side, up)
  light_on_plane = np.array([float(np.dot(sun, forward)), float(np.dot(sun, side))])
  light_view_cos = float(light_on_plane[0] / max(np.linalg.norm(light_on_plane), 1e-5))

  view_height = camera_altitude_km + BOTTOM_RADIUS
  horizon_distance = math.sqrt(max(0.0, view_height * view_height - BOTTOM_RADIUS * BOTTOM_RADIUS))
  horizon_angle = math.acos(horizon_distance / view_height)
  horizon_zenith_angle = PI - horizon_angle

  intersects_ground = direction[1] < 0.0
  if not intersects_ground:
    coord = math.acos(max(-1.0, min(1.0, view_zenith_cos))) / horizon_zenith_angle
    coord = 1.0 - math.sqrt(1.0 - coord)
    v = coord * 0.5
  else:
    coord = (math.acos(max(-1.0, min(1.0, view_zenith_cos))) - horizon_zenith_angle) / horizon_angle
    v = math.sqrt(coord) * 0.5 + 0.5

  u = math.sqrt(-light_view_cos * 0.5 + 0.5)
  u = from_unit_to_sub_uvs(np.array(u), SKY_VIEW_WIDTH)
  v = from_unit_to_sub_uvs(np.array(v), SKY_VIEW_HEIGHT)
  return bilinear(sky_view, np.array(float(u)), np.array(float(v)))


def environment_irradiance(
    transmittance_lut: np.ndarray,
    multi_scattering_lut: np.ndarray,
    camera_altitude_km: float,
    sun: np.ndarray,
    normal: np.ndarray,
    samples_per_axis: int = 64,
) -> np.ndarray:
  """Cosine convolution E/pi of the sky around a normal, in engine units (the engine's sun intensity)."""
  sky_view = build_sky_view_lut_cache(transmittance_lut, multi_scattering_lut, camera_altitude_km, sun)

  up = normal / np.linalg.norm(normal)
  tangent = np.array([0.0, 0.0, 1.0]) if abs(up[0]) > 0.9 else np.array([1.0, 0.0, 0.0])
  tangent = tangent - up * float(np.dot(tangent, up))
  tangent /= np.linalg.norm(tangent)
  bitangent = np.cross(up, tangent)

  axis = np.arange(samples_per_axis) + 0.5
  u1, u2 = np.meshgrid(axis / samples_per_axis, axis / samples_per_axis, indexing="ij")
  cos_theta = np.sqrt(1.0 - u1)
  sin_theta = np.sqrt(u1)
  phi = 2.0 * PI * u2

  directions = (
      sin_theta[..., None] * np.cos(phi)[..., None] * tangent
      + sin_theta[..., None] * np.sin(phi)[..., None] * bitangent
      + cos_theta[..., None] * up
  )
  radiance = np.zeros(directions.shape[:-1] + (3,))
  for index in range(directions.shape[0]):
    for other in range(directions.shape[1]):
      radiance[index, other] = sample_sky_view_table(sky_view, camera_altitude_km, directions[index, other], sun)
  # Cosine weighted sampling: E/pi is the mean of the radiance samples.
  return radiance.reshape(-1, 3).mean(axis=0) * FULL_SETTINGS["SUN_INTENSITY"] * S["ATMOSPHERE_SKY_INTENSITY"]


# ---------------------------------------------------------------------- main --------------



def sun_path(hours: float) -> tuple:
  """Mirror of atmosphere::sunPosition in AtmosphereModel.ixx."""
  day_length = max(SUNSET_HOUR - SUNRISE_HOUR, 0.001)
  fraction = (hours - SUNRISE_HOUR) / day_length
  elevation = MAX_ELEVATION_DEGREES * math.sin(math.pi * fraction)
  azimuth = RISE_AZIMUTH_DEGREES + 180.0 * fraction
  return elevation, azimuth


def print_sun_report(transmittance: np.ndarray) -> None:
  """The directional light the CPU model hands to the rest of the engine, per hour of the day."""
  print("sun light (transmittance toward the sun from the ground)")
  for hours in (6.0, 8.0, 10.0, 12.0, 14.8, 16.0, 18.0, 20.0):
    elevation, azimuth = sun_path(hours)
    mu = math.sin(math.radians(elevation))
    # The table is indexed by absolute height, and the engine's ground sits an offset above the
    # bottom radius (a march starting exactly on the sphere would graze it for its whole length).
    trans = sample_transmittance_lut(transmittance, BOTTOM_RADIUS + S["ATMOSPHERE_PLANET_RADIUS_OFFSET_KM"], mu) \
        if mu > 0.0 else np.zeros(3)
    luminance = float(np.dot(trans, LUMA_WEIGHTS))
    intensity = FULL_SETTINGS["SUN_INTENSITY"] * luminance
    color = trans / luminance if luminance > 1e-6 else np.ones(3)
    print(f"  hour {hours:5.1f}  elevation {elevation:7.2f}  transmittance {np.round(trans, 4)}  "
          f"intensity {intensity:.4f}  color {np.round(color, 4)}")


def main() -> None:
  parser = argparse.ArgumentParser(description=__doc__)
  parser.add_argument("--sky", action="store_true", help="also print sky radiance probes")
  parser.add_argument("--sky-view", action="store_true", help="also print the sky view table probes")
  parser.add_argument("--aerial", action="store_true", help="also print aerial perspective froxel probes")
  parser.add_argument("--irradiance", action="store_true", help="also print the environment irradiance probes")
  parser.add_argument("--sun", action="store_true", help="also print the directional light per hour of the day")
  arguments = parser.parse_args()

  transmittance = build_transmittance_lut()
  print(f"transmittance LUT {TRANSMITTANCE_WIDTH}x{TRANSMITTANCE_HEIGHT} (x = view zenith, y = height)")
  print(f"  zenith, sea level    : {np.round(transmittance[0, 0], 4)}")
  print(f"  45 deg, sea level    : {np.round(transmittance[TRANSMITTANCE_WIDTH // 2, 0], 4)}")
  print(f"  horizon, sea level   : {np.round(transmittance[TRANSMITTANCE_WIDTH - 1, 0], 4)}")
  print(f"  zenith, 50 km        : {np.round(transmittance[0, TRANSMITTANCE_HEIGHT // 2], 4)}")

  multi_scattering = build_multiple_scattering_lut(transmittance)
  print(f"multiple scattering LUT {MULTI_SCATTERING_SIZE}x{MULTI_SCATTERING_SIZE} (x = sun zenith, y = altitude)")
  sun_probes = (
      ("up", MULTI_SCATTERING_SIZE - 1),
      ("30 deg", int(MULTI_SCATTERING_SIZE * 0.933)),
      ("horizon", MULTI_SCATTERING_SIZE // 2),
  )
  for name, column in sun_probes:
    print(f"  sun {name:8s}, ground : {np.round(multi_scattering[column, 0], 6)}")
  up_20km = multi_scattering[MULTI_SCATTERING_SIZE - 1, MULTI_SCATTERING_SIZE // 5]
  print(f"  sun up, 20 km        : {np.round(up_20km, 6)}")
  print(f"  min / max            : {multi_scattering.min():.3e} / {multi_scattering.max():.3e}")

  if arguments.sky:
    position = np.array([0.0, BOTTOM_RADIUS + 0.002, 0.0])
    sun_zenith = math.radians(60.0)
    sun = np.array([math.sin(sun_zenith), math.cos(sun_zenith), 0.0])
    print("sky radiance, camera 2 m up, sun 30 degrees high, sun azimuth = view azimuth")
    for elevation_degrees in (90.0, 45.0, 10.0, 2.0):
      elevation = math.radians(elevation_degrees)
      direction = np.array([math.cos(elevation), math.sin(elevation), 0.0])
      luminance, _, _ = integrate_scattered_luminance(
          position,
          direction,
          sun,
          transmittance,
          isotropic_phases=False,
          ground_bounce=False,
          multi_scattering=multi_scattering,
          samples=64,
      )
      print(f"  {elevation_degrees:5.1f} deg elevation: {np.round(luminance[0], 6)}")

  # The engine's default sun (EngineSettings), seen from the default camera altitude: the world
  # space direction toward it, and the zenith angle the lookup tables are parameterised by.
  elevation, azimuth = sun_path(FULL_SETTINGS["SUN_TIME_OF_DAY_HOURS"])
  print(f"sun {FULL_SETTINGS['SUN_TIME_OF_DAY_HOURS']:.1f} h: elevation {elevation:.2f} deg, azimuth {azimuth:.2f} deg")
  travel = -np.array([math.cos(math.radians(elevation)) * math.sin(math.radians(azimuth)),
                      math.sin(math.radians(elevation)),
                      math.cos(math.radians(elevation)) * math.cos(math.radians(azimuth))])
  sun = -travel
  sun_zenith_cos_default = float(sun[1])

  if arguments.sky_view:
    sky_view = build_sky_view_lut(transmittance, multi_scattering, CAMERA_ALTITUDE_KM, sun_zenith_cos_default)
    print(f"sky view table {SKY_VIEW_WIDTH}x{SKY_VIEW_HEIGHT}")
    print(f"  camera {CAMERA_ALTITUDE_KM} km up, sun zenith cos {sun_zenith_cos_default:.4f}")
    for name, x, y in (
        ("zenith", 0, 0),
        ("above horizon", SKY_VIEW_WIDTH // 2, SKY_VIEW_HEIGHT // 2 - 4),
        ("horizon", SKY_VIEW_WIDTH // 2, SKY_VIEW_HEIGHT // 2 - 1),
        ("toward sun", SKY_VIEW_WIDTH - 1, SKY_VIEW_HEIGHT // 2 - 1),
        ("ground", SKY_VIEW_WIDTH // 2, SKY_VIEW_HEIGHT - 1),
    ):
      print(f"  {name:14s} [{x:3d},{y:3d}]: {np.round(sky_view[x, y], 6)}")

  if arguments.aerial:
    # The centered screen ray of the default camera, seen through the four directions a yaw of
    # CAMERA_START_YAW_DEGREES can mean (the engine's rotation handedness picks one of them).
    yaw = math.radians(FULL_SETTINGS["CAMERA_START_YAW_DEGREES"])
    # The sun has to keep its real azimuth relative to the view, otherwise the Mie peak lands in
    # the wrong place and the in-scatter is off by tens of percent.
    print(f"sun direction (toward it) {np.round(sun, 4)}, view yaw {FULL_SETTINGS['CAMERA_START_YAW_DEGREES']} deg")
    for label, horizontal in (
        ("+sin/+cos (lh, y up)", np.array([math.sin(yaw), 0.0, math.cos(yaw)])),
        ("+sin/-cos (rh, y up)", np.array([math.sin(yaw), 0.0, -math.cos(yaw)])),
        ("-sin/+cos", np.array([-math.sin(yaw), 0.0, math.cos(yaw)])),
        ("-sin/-cos", np.array([-math.sin(yaw), 0.0, -math.cos(yaw)])),
    ):
      probes = aerial_perspective_probe(
          transmittance, multi_scattering, CAMERA_ALTITUDE_KM, horizontal, sun, (0, 5, 16, 31)
      )
      print(f"aerial perspective, camera {CAMERA_ALTITUDE_KM} km up, direction {label}")
      for distance, luminance, transmittance_value in probes:
        print(f"  {distance * 1000.0:9.1f} m: in-scatter {np.round(luminance, 6)} T {transmittance_value:.5f}")

  if arguments.sun:
    print_sun_report(transmittance)

  if arguments.irradiance:
    # The environment cube stores E/pi, so this is what the diffuse ambient of the scene sees.
    print("environment irradiance (engine units, E/pi)")
    probes = (
        ("up", np.array([0.0, 1.0, 0.0])),
        ("+x", np.array([1.0, 0.0, 0.0])),
        ("down", np.array([0.0, -1.0, 0.0])),
    )
    for axis_name, normal in probes:
      value = environment_irradiance(transmittance, multi_scattering, CAMERA_ALTITUDE_KM, sun, normal)
      print(f"  normal {axis_name:4s}: {np.round(value, 5)}")
    # The probes are in engine units, so the ratio has to undo the same scale they were
    # converted with (sun intensity times the sky intensity knob).
    illuminance_scale = FULL_SETTINGS["SUN_INTENSITY"] * S["ATMOSPHERE_SKY_INTENSITY"]
    up_normal = np.array([0.0, 1.0, 0.0])
    up_value = environment_irradiance(transmittance, multi_scattering, CAMERA_ALTITUDE_KM, sun, up_normal)
    diffuse = float(np.mean(up_value)) / illuminance_scale * PI
    print(f"  sky irradiance / sun horizontal illuminance: {diffuse / sun[1]:.3f}")


if __name__ == "__main__":
  main()
