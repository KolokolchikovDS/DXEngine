"""Independent CPU reference for the DXEngine procedural cloud noise.

Mirrors Source/Shaders/Include/Clouds.hlsli and the three generation shaders in numpy: the same
integer hash, the same wrapping lattice, the same octave weights, so the generated textures can be
checked against numbers that come from a completely different implementation. The noise
frequencies are parsed from the shaders themselves and the texture sizes from EngineSettings.h,
so the two cannot drift.

Usage:
  python cloud_noise_reference.py                    # statistics and tiling checks
  python cloud_noise_reference.py --image out.png    # + one slice of each generated field
"""

from __future__ import annotations

import argparse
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


def perlin_worley(position: np.ndarray, frequency: int) -> np.ndarray:
  gradient = perlin_fbm(position, frequency, 4)
  cells = worley_fbm(position, frequency)
  return np.clip((gradient - cells) / np.maximum(np.float32(1.0) - cells, np.float32(1e-4)), np.float32(0.0), np.float32(1.0))


def shape_field(position: np.ndarray) -> np.ndarray:
  frequency = shader_constant("CloudNoiseShape.hlsl", "c_shapeFrequency")
  return np.stack(
      [perlin_worley(position, frequency),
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
    "shape": (shape_field, ("r perlin-worley", "g cell fbm", "b cell fbm x2", "a cell fbm x4")),
    "detail": (detail_field, ("r cell fbm", "g cell fbm x2", "b cell fbm x4", "a -")),
    "weather": (weather_field, ("r coverage", "g cloud type", "b fine coverage", "a -")),
}


def random_positions(count: int, seed: int) -> np.ndarray:
  generator = np.random.default_rng(seed)
  return generator.random((count, 3), dtype=np.float32)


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


def main() -> None:
  parser = argparse.ArgumentParser(description=__doc__)
  parser.add_argument("--image", type=Path, help="write one slice of each generated field to this PNG")
  parser.add_argument("--size", type=int, default=256, help="slice resolution of --image")
  parser.add_argument("--depth", type=float, default=0.25, help="position of the slice on the third axis")
  arguments = parser.parse_args()

  print(f"texture sizes: shape {SETTINGS['CLOUDS_NOISE_SHAPE_SIZE']:.0f}^3, "
        f"detail {SETTINGS['CLOUDS_NOISE_DETAIL_SIZE']:.0f}^3, "
        f"weather {SETTINGS['CLOUDS_WEATHER_MAP_SIZE']:.0f}^2")
  report_statistics()
  report_tiling()
  if arguments.image:
    write_slices(arguments.image, arguments.size, np.float32(arguments.depth))


if __name__ == "__main__":
  main()
