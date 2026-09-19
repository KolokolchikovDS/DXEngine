"""Independent CPU reference for the DXEngine procedural cloud noise and layer.

Mirrors Source/Shaders/Include/Clouds.hlsli and the generation shaders in numpy: the same integer
hash, the same wrapping lattice, the same octave weights, so the generated textures and the density
the march walks through can be checked against numbers that come from a completely different
implementation. The noise frequencies are parsed from the shaders themselves and the layer, the
coverage and the extinction from EngineSettings.h, so the two cannot drift.

Usage:
  python cloud_noise_reference.py                    # statistics and tiling checks
  python cloud_noise_reference.py --layer            # vertical columns through the cloud layer
  python cloud_noise_reference.py --image out.png    # + one slice of each generated field
"""

from __future__ import annotations

import argparse
import math
import re
from pathlib import Path

import numpy as np

SETTINGS_RELATIVE = Path("Source/Engine/Foundation/Shared/EngineSettings.h")
SHADER_DIRECTORY_RELATIVE = Path("Source/Shaders/Clouds")

CELL_OFFSETS = np.array(
    [[offset_x, offset_y, offset_z] for offset_z in (-1, 0, 1) for offset_y in (-1, 0, 1) for offset_x in (-1, 0, 1)],
    dtype=np.int32,
)


def find_repo_file(relative: Path) -> Path:
  start = Path(__file__).resolve().parent
  for parent in (start, *start.parents):
    candidate = parent / relative
    if candidate.is_file():
      return candidate
  raise FileNotFoundError(f"{relative} not found above {start}")


def load_settings() -> dict[str, float]:
  text = find_repo_file(SETTINGS_RELATIVE).read_text(encoding="utf-8", errors="ignore")
  values: dict[str, float] = {}
  for name, raw in re.findall(r"#define\s+([A-Z0-9_]+)\s+(-?[\w.]+f?)", text):
    values[name] = float(raw.rstrip("f"))
  return values


def shader_constant(shader_name: str, constant: str) -> int:
  text = find_repo_file(SHADER_DIRECTORY_RELATIVE / shader_name).read_text(encoding="utf-8")
  match = re.search(rf"static const uint {constant}\s*=\s*(\d+)", text)
  if match is None:
    raise ValueError(f"{constant} not found in {shader_name}")
  return int(match.group(1))


SETTINGS = load_settings()


def lerp(start: np.ndarray, end: np.ndarray, weight: np.ndarray) -> np.ndarray:
  return start + (end - start) * weight


def hash_cells(cells: np.ndarray) -> np.ndarray:
  state = cells.astype(np.uint32).copy()
  state = state * np.uint32(1664525) + np.uint32(1013904223)
  state[:, 0] = state[:, 0] + state[:, 1] * state[:, 2]
  state[:, 1] = state[:, 1] + state[:, 2] * state[:, 0]
  state[:, 2] = state[:, 2] + state[:, 0] * state[:, 1]
  state = state ^ (state >> np.uint32(16))
  state[:, 0] = state[:, 0] + state[:, 1] * state[:, 2]
  state[:, 1] = state[:, 1] + state[:, 2] * state[:, 0]
  state[:, 2] = state[:, 2] + state[:, 0] * state[:, 1]
  return state


def hash_to_unit_cell(cells: np.ndarray) -> np.ndarray:
  return (hash_cells(cells) >> np.uint32(8)) * np.float32(1.0 / 16777216.0)


def hash_to_gradient(cells: np.ndarray) -> np.ndarray:
  component = (hash_cells(cells) >> np.uint32(8)) * np.float32(2.0 / 16777215.0) - np.float32(1.0)
  length_squared = np.sum(component * component, axis=1)
  normalised = component / np.sqrt(np.maximum(length_squared, np.float32(1e-12)))[:, None]
  return np.where(length_squared[:, None] > np.float32(1e-6), normalised, np.float32([0.0, 1.0, 0.0]))


def wrap_cells(cells: np.ndarray, cell_count: int) -> np.ndarray:
  return ((cells % cell_count) + cell_count) % cell_count


def worley_distance(position: np.ndarray, frequency: int) -> np.ndarray:
  scaled = position * np.float32(frequency)
  base = np.floor(scaled).astype(np.int32)

  closest = np.full(len(position), np.float32(10.0))
  for offset in CELL_OFFSETS:
    cell = base + offset
    centre = cell.astype(np.float32) + hash_to_unit_cell(wrap_cells(cell, frequency))
    closest = np.minimum(closest, np.sqrt(np.sum((scaled - centre) ** 2, axis=1)))
  return np.clip(closest, np.float32(0.0), np.float32(1.0))


def worley_fbm(position: np.ndarray, frequency: int) -> np.ndarray:
  return (
      np.float32(0.625) * (np.float32(1.0) - worley_distance(position, frequency))
      + np.float32(0.25) * (np.float32(1.0) - worley_distance(position, frequency * 2))
      + np.float32(0.125) * (np.float32(1.0) - worley_distance(position, frequency * 4))
  )


def perlin_corner(base: np.ndarray, offset: np.ndarray, cell_count: int, local: np.ndarray) -> np.ndarray:
  return np.sum(hash_to_gradient(wrap_cells(base + offset, cell_count)) * (local - offset.astype(np.float32)), axis=1)


def perlin(position: np.ndarray, frequency: int) -> np.ndarray:
  scaled = position * np.float32(frequency)
  base = np.floor(scaled).astype(np.int32)
  local = scaled - base.astype(np.float32)
  fade = local * local * local * (local * (local * np.float32(6.0) - np.float32(15.0)) + np.float32(10.0))

  plane_z0 = np.stack(
      [perlin_corner(base, np.array([offset_x, offset_y, 0], dtype=np.int32), frequency, local)
       for offset_x, offset_y in ((0, 0), (1, 0), (0, 1), (1, 1))],
      axis=1)
  plane_z1 = np.stack(
      [perlin_corner(base, np.array([offset_x, offset_y, 1], dtype=np.int32), frequency, local)
       for offset_x, offset_y in ((0, 0), (1, 0), (0, 1), (1, 1))],
      axis=1)

  blended = lerp(lerp(plane_z0[:, 0:2], plane_z0[:, 2:4], fade[:, 1:2]),
                 lerp(plane_z1[:, 0:2], plane_z1[:, 2:4], fade[:, 1:2]),
                 fade[:, 2:3])
  return lerp(blended[:, 0], blended[:, 1], fade[:, 0])


def perlin_fbm(position: np.ndarray, frequency: int, octaves: int) -> np.ndarray:
  # The amplitude total is deliberately not divided out: the first octave dominates, which is what
  # keeps the contrast of the field (see Clouds.hlsli).
  value = np.zeros(len(position), dtype=np.float32)
  amplitude = np.float32(1.0)
  for octave in range(octaves):
    value = value + amplitude * perlin(position, frequency << octave)
    amplitude = amplitude * np.float32(0.5)
  return np.clip(value + np.float32(0.5), np.float32(0.0), np.float32(1.0))


def base_shape(gradient: np.ndarray, cells: np.ndarray) -> np.ndarray:
  eroded = cells * np.float32(SETTINGS["CLOUDS_SHAPE_EROSION"])
  return np.clip((gradient - eroded) / np.maximum(np.float32(1.0) - eroded, np.float32(1e-4)), np.float32(0.0), np.float32(1.0))


def shape_field(position: np.ndarray) -> np.ndarray:
  frequency = shader_constant("CloudNoiseShape.hlsl", "c_shapeFrequency")
  return np.stack(
      [perlin_fbm(position, frequency, 4),
       worley_fbm(position, frequency),
       worley_fbm(position, frequency * 2),
       worley_fbm(position, frequency * 4)],
      axis=1)


def detail_field(position: np.ndarray) -> np.ndarray:
  frequency = shader_constant("CloudNoiseDetail.hlsl", "c_detailFrequency")
  return np.stack(
      [worley_fbm(position, frequency),
       worley_fbm(position, frequency * 2),
       worley_fbm(position, frequency * 4),
       np.ones(len(position), dtype=np.float32)],
      axis=1)


def weather_field(position: np.ndarray) -> np.ndarray:
  return np.stack(
      [perlin_fbm(position, shader_constant("CloudWeather.hlsl", "c_coverageFrequency"), 4),
       perlin_fbm(position, shader_constant("CloudWeather.hlsl", "c_typeFrequency"), 3),
       worley_fbm(position, shader_constant("CloudWeather.hlsl", "c_variationFrequency")),
       np.ones(len(position), dtype=np.float32)],
      axis=1)


FIELDS = {
    "shape": (shape_field, ("r gradient fbm", "g cell fbm", "b cell fbm x2", "a cell fbm x4")),
    "detail": (detail_field, ("r cell fbm", "g cell fbm x2", "b cell fbm x4", "a -")),
    "weather": (weather_field, ("r coverage", "g cloud type", "b fine coverage", "a -")),
}


def random_positions(count: int, seed: int) -> np.ndarray:
  generator = np.random.default_rng(seed)
  return generator.random((count, 3), dtype=np.float32)


def height_gradient(height_fraction: np.ndarray, type_field: np.ndarray) -> np.ndarray:
  top = np.float32(SETTINGS["CLOUDS_PROFILE_TOP_STRATUS"]) + type_field * (
      np.float32(SETTINGS["CLOUDS_PROFILE_TOP_CUMULUS"]) - np.float32(SETTINGS["CLOUDS_PROFILE_TOP_STRATUS"]))
  fade = np.float32(SETTINGS["CLOUDS_PROFILE_FADE"])
  fade_in = np.clip(height_fraction / fade, 0.0, 1.0)
  fade_out = np.clip((height_fraction - (top - fade)) / fade, 0.0, 1.0)
  return fade_in * fade_in * (3.0 - 2.0 * fade_in) * (1.0 - fade_out * fade_out * (3.0 - 2.0 * fade_out))


def density_at(world: np.ndarray, weather: np.ndarray) -> np.ndarray:
  """Density of the layer at world positions (all three in metres, as the shader has them: x, the
  altitude above the ground and z), the same chain the march runs and without the detail erosion that
  only ever removes density. `weather` carries one (coverage, cloud type, fine variation) row per
  position."""
  shape = shape_field(world / np.float32(SETTINGS["CLOUDS_SHAPE_TILE_KM"] * 1000.0))

  bottom = np.float32(SETTINGS["CLOUDS_LAYER_BOTTOM_KM"] * 1000.0)
  top = np.float32(SETTINGS["CLOUDS_LAYER_TOP_KM"] * 1000.0)
  height_fraction = np.clip((world[:, 1] - bottom) / np.float32(top - bottom), 0.0, 1.0)
  inside = ((world[:, 1] >= bottom) & (world[:, 1] <= top)).astype(np.float32)

  # The cell octave the height asks for, eroded into the gradient noise of the red channel.
  mid_blend = np.clip(height_fraction * SETTINGS["CLOUDS_SHAPE_HEIGHT_BLEND"], 0.0, 1.0)
  high_blend = np.clip(height_fraction * SETTINGS["CLOUDS_SHAPE_HEIGHT_BLEND"] - 1.0, 0.0, 1.0)
  cells = (np.float32(1.0) - mid_blend) * shape[:, 1] + mid_blend * (
      (np.float32(1.0) - high_blend) * shape[:, 2] + high_blend * shape[:, 3])

  coverage = np.clip((weather[:, 0] - (np.float32(1.0) - SETTINGS["CLOUDS_COVERAGE"])) /
                     SETTINGS["CLOUDS_COVERAGE_SPAN"], 0.0, 1.0)
  variation_floor = np.float32(SETTINGS["CLOUDS_VARIATION_FLOOR"])
  coverage = coverage * (variation_floor + (np.float32(1.0) - variation_floor) * weather[:, 2])

  density = base_shape(shape[:, 0], cells)
  density = np.clip((density - (np.float32(1.0) - coverage)) / np.maximum(coverage, np.float32(1e-4)), 0.0, 1.0)
  density = density * height_gradient(height_fraction, weather[:, 1])
  return density * inside


def column_density(world_xz: np.ndarray, heights: np.ndarray, weather: np.ndarray) -> np.ndarray:
  """Density of the layer along vertical columns, in [0, 1], without the detail erosion: the march
  adds that on top of it and it only ever removes density. `world_xz` is in metres, `heights` is the
  fraction of the layer, and `weather` carries the columns of the weather map the density is gated by
  (coverage, cloud type, fine variation)."""
  columns = len(world_xz)
  heights_m = (SETTINGS["CLOUDS_LAYER_BOTTOM_KM"] + heights * (
      SETTINGS["CLOUDS_LAYER_TOP_KM"] - SETTINGS["CLOUDS_LAYER_BOTTOM_KM"])) * np.float32(1000.0)

  world = np.stack([
      np.repeat(world_xz[:, 0], len(heights)),
      np.tile(heights_m, columns).astype(np.float32),
      np.repeat(world_xz[:, 1], len(heights)),
  ], axis=1)

  return density_at(world, np.repeat(weather, len(heights), axis=0)).reshape(columns, len(heights))


def report_layer(columns: int = 2048, steps: int = 64) -> None:
  heights = (np.arange(steps, dtype=np.float32) + np.float32(0.5)) / np.float32(steps)
  generator = np.random.default_rng(2024)
  weather_tile_meters = np.float32(SETTINGS["CLOUDS_WEATHER_TILE_KM"] * 1000.0)
  world_xz = generator.random((columns, 2), dtype=np.float32) * weather_tile_meters

  # The weather map is indexed in tiles of the world, so its coordinates are the world ones over
  # that tile; the shape noise is indexed in tiles of its own (CLOUDS_SHAPE_TILE_KM).
  weather_uv = world_xz / weather_tile_meters
  weather = weather_field(np.stack([weather_uv[:, 0], weather_uv[:, 1], np.full(columns, 0.5, dtype=np.float32)], axis=1))

  thickness_km = SETTINGS["CLOUDS_LAYER_TOP_KM"] - SETTINGS["CLOUDS_LAYER_BOTTOM_KM"]
  density = column_density(world_xz, heights, weather)
  optical_depth = density.sum(axis=1) * np.float32(thickness_km / steps) * np.float32(SETTINGS["CLOUDS_EXTINCTION"])
  transmittance = np.exp(-optical_depth)

  print(f"layer {SETTINGS['CLOUDS_LAYER_BOTTOM_KM']:.1f} to {SETTINGS['CLOUDS_LAYER_TOP_KM']:.1f} km, "
        f"coverage {SETTINGS['CLOUDS_COVERAGE']:.2f} over a span of {SETTINGS['CLOUDS_COVERAGE_SPAN']:.2f}, "
        f"extinction {SETTINGS['CLOUDS_EXTINCTION']:.2f} /km,")
  print(f"  overlay {SETTINGS['CLOUDS_NOISE_SHAPE_SIZE']:.0f}^3 shape, {SETTINGS['CLOUDS_NOISE_DETAIL_SIZE']:.0f}^3 detail, "
        f"{SETTINGS['CLOUDS_WEATHER_MAP_SIZE']:.0f}^2 weather over a {SETTINGS['CLOUDS_SHAPE_TILE_KM']:.1f} / "
        f"{SETTINGS['CLOUDS_DETAIL_TILE_KM']:.1f} / {SETTINGS['CLOUDS_WEATHER_TILE_KM']:.0f} km tile,")
  print(f"  {columns} vertical columns x {steps} steps:")
  print(f"  columns with any cloud   {(optical_depth > 0.1).mean() * 100:5.1f} %")
  print(f"  columns that hide the sun {(optical_depth > 2.0).mean() * 100:5.1f} %  (optical depth above 2, transmittance below {np.exp(-2.0):.2f})")
  print(f"  optical depth            mean {optical_depth.mean():.2f}  median {np.median(optical_depth):.2f}  "
        f"p95 {np.percentile(optical_depth, 95):.2f}  max {optical_depth.max():.2f}")
  print(f"  vertical transmittance   mean {transmittance.mean():.3f}  min {transmittance.min():.3f}")


def report_statistics() -> None:
  for name, (field, channels) in FIELDS.items():
    values = field(random_positions(4096, 1234))
    print(f"{name}:")
    for index, channel in enumerate(channels):
      column = values[:, index]
      print(f"  {channel:<18} mean {column.mean():.3f}  std {column.std():.3f}  "
            f"min {column.min():.3f}  max {column.max():.3f}")


def report_tiling() -> None:
  # The generators tile the unit cube: sampling one whole tile away has to reproduce the same
  # value, or the textures show seams wherever world space wraps around them.
  positions = random_positions(512, 42)
  print("tiling (max |value(x) - value(x + 1)| over the unit cube, 0 is exact):")
  for name, (field, _) in FIELDS.items():
    distances = []
    for axis in range(3):
      shifted = positions.copy()
      shifted[:, axis] += np.float32(1.0)
      distances.append(np.abs(field(positions) - field(shifted)).max())
    print(f"  {name:<8} x {distances[0]:.2e}  y {distances[1]:.2e}  z {distances[2]:.2e}")


def write_slices(path: Path, size: int, depth: float) -> None:
  from PIL import Image, ImageDraw

  panel_names = (("shape", 0), ("shape", 1), ("detail", 0), ("weather", 0))
  gutter = 2
  canvas = Image.new("L", (size * 2 + gutter, size * 2 + gutter), 0)

  coordinates = (np.arange(size, dtype=np.float32) + np.float32(0.5)) / np.float32(size)
  grid_x, grid_y = np.meshgrid(coordinates, coordinates)
  positions = np.stack(
      [grid_x.ravel(), grid_y.ravel(), np.full(size * size, depth, dtype=np.float32)], axis=1)

  for index, (field_name, channel) in enumerate(panel_names):
    field, _ = FIELDS[field_name]
    values = field(positions)[:, channel].reshape(size, size)
    panel = Image.fromarray(np.clip(values * 255.0, 0, 255).astype(np.uint8), mode="L")
    column = index % 2
    row = index // 2
    canvas.paste(panel, (column * (size + gutter), row * (size + gutter)))

  draw = ImageDraw.Draw(canvas)
  for index, (field_name, channel) in enumerate(panel_names):
    column = index % 2
    row = index // 2
    draw.text((column * (size + gutter) + 4, row * (size + gutter) + 4),
              f"{field_name} [{channel}]  z={depth:g}", fill=255)

  canvas.save(path)
  print(f"wrote {path}")


def sun_path(hours: float) -> tuple:
  """Mirror of app::sunLight's day (AtmosphereModel.ixx): the elevation peaks at
  SUN_MAX_ELEVATION_DEGREES halfway between sunrise and sunset and the azimuth runs 180 degrees on
  from SUN_RISE_AZIMUTH_DEGREES."""
  day_length = max(SETTINGS["SUN_SUNSET_HOUR"] - SETTINGS["SUN_SUNRISE_HOUR"], 0.001)
  fraction = (hours - SETTINGS["SUN_SUNRISE_HOUR"]) / day_length
  return (SETTINGS["SUN_MAX_ELEVATION_DEGREES"] * math.sin(math.pi * fraction),
          SETTINGS["SUN_RISE_AZIMUTH_DEGREES"] + 180.0 * fraction)


def sun_direction(elevation_degrees: float, azimuth_degrees: float) -> np.ndarray:
  """Unit vector toward the sun; the engine measures the azimuth from +Z toward +X."""
  elevation = math.radians(elevation_degrees)
  azimuth = math.radians(azimuth_degrees)
  return np.array([
      math.cos(elevation) * math.sin(azimuth),
      math.sin(elevation),
      math.cos(elevation) * math.cos(azimuth),
  ], dtype=np.float64)


def shadow_transmittance(hours: float, area_km: float, grid: int, steps: int,
                         sun_elevation: float = None, sun_azimuth: float = None) -> tuple:
  """What the cloud shadow map holds over a square of the world: the transmittance of the sun light
  on its way down through the layer, one value per ground position, which is what the scene shading
  multiplies the sun by. The ground is the engine's (altitude 0), the ray follows the sun from there
  through the layer, and the walk is the one the shadow pass makes. Returns (values, elevation,
  azimuth)."""
  if sun_elevation is None or sun_azimuth is None:
    sun_elevation, sun_azimuth = sun_path(hours)

  direction = sun_direction(sun_elevation, sun_azimuth)
  axis = ((np.arange(grid, dtype=np.float64) + 0.5) / grid * area_km * 1000.0) - area_km * 500.0
  ground_x, ground_z = np.meshgrid(axis, axis)

  if direction[1] <= 0.01:
    return np.ones((grid, grid), dtype=np.float32), sun_elevation, sun_azimuth

  bottom = SETTINGS["CLOUDS_LAYER_BOTTOM_KM"] * 1000.0
  top = SETTINGS["CLOUDS_LAYER_TOP_KM"] * 1000.0
  altitudes = bottom + (np.arange(steps, dtype=np.float64) + 0.5) / steps * (top - bottom)

  # Every sample of every column at once: distance along the ray from the ground, then the position
  # it lands on, in the metres the shader samples the fields with.
  distance = altitudes / direction[1]
  world = np.stack([
      (ground_x.ravel()[None, :] + direction[0] * distance[:, None]).ravel(),
      np.tile(altitudes, grid * grid),
      (ground_z.ravel()[None, :] + direction[2] * distance[:, None]).ravel(),
  ], axis=1)

  weather_tile = np.float32(SETTINGS["CLOUDS_WEATHER_TILE_KM"] * 1000.0)
  weather_uv = world[:, [0, 2]] / weather_tile
  weather = weather_field(np.stack([weather_uv[:, 0], weather_uv[:, 1],
                                    np.full(len(world), 0.5, dtype=np.float32)], axis=1))

  step_length_km = (top - bottom) / steps / direction[1] / 1000.0
  optical_depth = density_at(world, weather).reshape(steps, grid * grid).sum(axis=0) * np.float32(
      step_length_km * SETTINGS["CLOUDS_EXTINCTION"])
  return np.exp(-optical_depth).reshape(grid, grid).astype(np.float32), sun_elevation, sun_azimuth


def report_shadow(hours: float, area_km: float, grid: int, steps: int, image: Path = None) -> None:
  values, elevation, azimuth = shadow_transmittance(hours, area_km, grid, steps)
  center = values[grid // 2, grid // 2]

  print(f"cloud shadow at {hours:.1f} h  (sun {elevation:.1f} deg up, azimuth {azimuth:.1f} deg),")
  print(f"  over a {area_km:g} km square of the ground, {grid}x{grid} positions, {steps} samples along the sun:")
  print(f"  transmittance            mean {values.mean():.3f}  median {np.median(values):.3f}  "
        f"min {values.min():.3f}  max {values.max():.3f}")
  print(f"  positions in shadow      {(values < 1 - SETTINGS['CLOUDS_SHADOW_MIN_TRANSMITTANCE']).mean() * 100:5.1f} %  "
        f"(the shading floors a fully shadowed one at {SETTINGS['CLOUDS_SHADOW_MIN_TRANSMITTANCE']:.2f})")
  print(f"  at the middle (origin)   {center:.3f}  ->  the sun there is multiplied by "
        f"{SETTINGS['CLOUDS_SHADOW_MIN_TRANSMITTANCE'] + (1 - SETTINGS['CLOUDS_SHADOW_MIN_TRANSMITTANCE']) * center:.3f}")
  print(f"  the shadow map itself covers {SETTINGS['CLOUDS_SHADOW_EXTENT_KM']:g} km around the camera, "
        f"{SETTINGS['CLOUDS_SHADOW_MAP_SIZE']:.0f}^2 texels")

  if image:
    from PIL import Image
    Image.fromarray((np.clip(values, 0.0, 1.0) * 255.0).astype(np.uint8), mode="L").transpose(
        Image.FLIP_TOP_BOTTOM).save(image)
    print(f"wrote {image} (x to the right, z up, black = no sun through the layer)")


def main() -> None:
  parser = argparse.ArgumentParser(description=__doc__)
  parser.add_argument("--image", type=Path, help="write one slice of each generated field to this PNG")
  parser.add_argument("--size", type=int, default=256, help="slice resolution of --image")
  parser.add_argument("--depth", type=float, default=0.25, help="position of the slice on the third axis")
  parser.add_argument("--layer", action="store_true", help="report vertical columns through the cloud layer")
  parser.add_argument("--shadow", action="store_true",
                      help="report the cloud shadow over a square of the ground (what the shading reads)")
  parser.add_argument("--shadow-image", type=Path, help="write the --shadow square to this PNG")
  parser.add_argument("--sun-hours", type=float, default=SETTINGS["SUN_TIME_OF_DAY_HOURS"],
                      help="time of day of --shadow (default: SUN_TIME_OF_DAY_HOURS)")
  parser.add_argument("--area-km", type=float, default=4.0, help="size of the square --shadow covers")
  parser.add_argument("--grid", type=int, default=128, help="resolution of the square --shadow covers")
  parser.add_argument("--steps", type=int, default=32, help="samples along the sun per shadow position")
  arguments = parser.parse_args()

  print(f"texture sizes: shape {SETTINGS['CLOUDS_NOISE_SHAPE_SIZE']:.0f}^3, "
        f"detail {SETTINGS['CLOUDS_NOISE_DETAIL_SIZE']:.0f}^3, "
        f"weather {SETTINGS['CLOUDS_WEATHER_MAP_SIZE']:.0f}^2")
  report_statistics()
  report_tiling()
  if arguments.layer:
    report_layer()
  if arguments.shadow:
    report_shadow(arguments.sun_hours, arguments.area_km, arguments.grid, arguments.steps,
                  arguments.shadow_image)
  if arguments.image:
    write_slices(arguments.image, arguments.size, np.float32(arguments.depth))


if __name__ == "__main__":
  main()
