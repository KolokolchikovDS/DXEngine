"""Writes the flat ground test scene: a ground of many small tiles, nothing else.

The cloud layer's shadow is kilometres wide (the shape noise tiles at CLOUDS_SHAPE_TILE_KM), so a
scene the size of the bistro sits inside a single patch of it and the shadow reads as a uniform
dimming rather than as a shadow. This ground is SIZE_KM across - a few patches of the layer - and it
fits what frames and lights it:

- the ground sits at y = 0, which is the surface the atmosphere, the sun and the shadow map all call
  the ground, so nothing about the scene has to be offset;
- it stays small enough that the camera framing (`CApp::frameCameraOnScene`, which stands
  `distance = radius / tan(halfFov) * 1.25` away) keeps it close: a bigger ground is framed from
  proportionally further out, and the aerial perspective (ATMOSPHERE_AERIAL_PERSPECTIVE_DISTANCE_KM)
  then washes it into the sky - which reads as "the ground is not there";
- it fits inside the square the cloud shadow map covers (CLOUDS_SHADOW_EXTENT_KM), so every part of
  it shows what the clouds above are doing.

It is many tiles rather than one mesh because culling - and any bug in it - then takes out a piece of
the ground instead of all of it, and each tile carries its own small bounds.

Authored as plain glTF 2.0: one shared vertex buffer, one index accessor per tile over a shared index
view, counter-clockwise front faces seen from the normal's side (the importer mirrors z and reverses
the winding for the left-handed pipeline), +Y normals, no textures.

    python Resources/Tools/generate_flat_ground_scene.py
"""

import argparse
import json
import struct
from pathlib import Path

SIZE_KM = 4.0
TILES = 8
CELLS_PER_TILE = 8
BASE_COLOR = (0.45, 0.44, 0.42, 1.0)
ROUGHNESS = 0.9


def build_geometry():
    cells = TILES * CELLS_PER_TILE
    step = SIZE_KM * 1000.0 / cells
    half = 0.5 * SIZE_KM * 1000.0
    stride = cells + 1

    positions = []
    normals = []
    uvs = []
    for row in range(stride):
        for col in range(stride):
            positions.append((-half + col * step, 0.0, -half + row * step))
            normals.append((0.0, 1.0, 0.0))
            uvs.append((col / cells, row / cells))

    # Counter-clockwise seen from above, i.e. cross(edge1, edge2) along +Y: the importer's mirror and
    # winding reversal keep these front faces front.
    tiles = []
    for tileRow in range(TILES):
        for tileCol in range(TILES):
            indices = []
            for row in range(tileRow * CELLS_PER_TILE, (tileRow + 1) * CELLS_PER_TILE):
                for col in range(tileCol * CELLS_PER_TILE, (tileCol + 1) * CELLS_PER_TILE):
                    corner = row * stride + col
                    right = corner + 1
                    down = corner + stride
                    diagonal = down + 1
                    indices += [corner, down, right, right, down, diagonal]
            tiles.append((tileRow, tileCol, indices))

    return positions, normals, uvs, tiles


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path("Resources/Assets/Scenes/FlatGround"),
                        help="directory the scene is written into")
    arguments = parser.parse_args()

    positions, normals, uvs, tiles = build_geometry()

    sections = [
        (b"".join(struct.pack("<3f", *value) for value in positions), 34962),
        (b"".join(struct.pack("<3f", *value) for value in normals), 34962),
        (b"".join(struct.pack("<2f", *value) for value in uvs), 34962),
        (b"".join(struct.pack("<I", index) for _, _, indices in tiles for index in indices), 34963),
    ]

    payload = b""
    views = []
    for data, target in sections:
        views.append({"buffer": 0, "byteOffset": len(payload), "byteLength": len(data), "target": target})
        payload += data

    # One shared vertex set, then one index accessor per tile: the vertices are a grid and what makes
    # a tile a mesh of its own is its slice of the indices.
    accessors = [
        {
            "bufferView": 0,
            "componentType": 5126,
            "count": len(positions),
            "type": "VEC3",
            "min": [min(value[0] for value in positions), 0.0, min(value[2] for value in positions)],
            "max": [max(value[0] for value in positions), 0.0, max(value[2] for value in positions)],
        },
        {"bufferView": 1, "componentType": 5126, "count": len(normals), "type": "VEC3"},
        {"bufferView": 2, "componentType": 5126, "count": len(uvs), "type": "VEC2"},
    ]

    meshes = []
    nodes = []
    for index, (tileRow, tileCol, indices) in enumerate(tiles):
        accessors.append({
            "bufferView": 3,
            "byteOffset": sum(len(other) * 4 for _, _, other in tiles[:index]),
            "componentType": 5125,
            "count": len(indices),
            "type": "SCALAR",
        })
        meshes.append({
            "name": f"Ground_{tileRow}_{tileCol}",
            "primitives": [{
                "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
                "indices": 3 + index,
                "material": 0,
                "mode": 4,
            }],
        })
        nodes.append({"name": f"Ground_{tileRow}_{tileCol}", "mesh": index})

    gltf = {
        "asset": {"version": "2.0", "generator": "DXEngine flat ground tool"},
        "scene": 0,
        "scenes": [{"name": "FlatGround", "nodes": list(range(len(nodes)))}],
        "nodes": nodes,
        "meshes": meshes,
        "materials": [{
            "name": "Ground",
            "pbrMetallicRoughness": {
                "baseColorFactor": list(BASE_COLOR),
                "metallicFactor": 0.0,
                "roughnessFactor": ROUGHNESS,
            },
        }],
        "accessors": accessors,
        "bufferViews": views,
        "buffers": [{"uri": "FlatGround.bin", "byteLength": len(payload)}],
    }

    output = arguments.output
    output.mkdir(parents=True, exist_ok=True)
    (output / "FlatGround.gltf").write_text(json.dumps(gltf, indent=2), encoding="utf-8")
    (output / "FlatGround.bin").write_bytes(payload)

    print(f"{output}: {SIZE_KM:g} km square in {TILES}x{TILES} tiles of "
          f"{SIZE_KM / TILES:g} km, {len(positions)} vertices, "
          f"{sum(len(indices) for _, _, indices in tiles) // 3} triangles, {len(payload)} bytes")


if __name__ == "__main__":
    main()
