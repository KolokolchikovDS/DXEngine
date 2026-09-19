"""Writes the flat ground test scene: one very large plane, nothing else.

The cloud layer's shadow is kilometres wide (the shape noise tiles at CLOUDS_SHAPE_TILE_KM), so a
scene the size of the bistro sits inside a single patch of it and the shadow reads as a uniform
dimming rather than as a shadow. This scene is SIZE_KM across, which is a few patches of the layer
and small enough to stay inside the square the shadow map covers (CLOUDS_SHADOW_EXTENT_KM), so the
whole floor shows what the clouds above it are doing.

Authored as plain glTF 2.0: counter-clockwise front faces seen from the normal's side (the importer
mirrors z and reverses the winding for the left-handed pipeline), +Y normals, no textures.

    python Resources/Tools/generate_flat_ground_scene.py
"""

import argparse
import json
import struct
from pathlib import Path

SIZE_KM = 16.0
CELLS = 64
BASE_COLOR = (0.45, 0.44, 0.42, 1.0)
ROUGHNESS = 0.9


def build_geometry():
    step = SIZE_KM * 1000.0 / CELLS
    half = 0.5 * SIZE_KM * 1000.0

    positions = []
    normals = []
    uvs = []
    for row in range(CELLS + 1):
        for col in range(CELLS + 1):
            positions.append((-half + col * step, 0.0, -half + row * step))
            normals.append((0.0, 1.0, 0.0))
            uvs.append((col / CELLS, row / CELLS))

    # Counter-clockwise seen from above, i.e. cross(edge1, edge2) along +Y: the importer's mirror and
    # winding reversal keep these front faces front.
    indices = []
    stride = CELLS + 1
    for row in range(CELLS):
        for col in range(CELLS):
            corner = row * stride + col
            right = corner + 1
            down = corner + stride
            diagonal = down + 1
            indices += [corner, down, right, right, down, diagonal]

    return positions, normals, uvs, indices


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path("Resources/Assets/Scenes/FlatGround"),
                        help="directory the scene is written into")
    arguments = parser.parse_args()

    positions, normals, uvs, indices = build_geometry()

    positionBytes = b"".join(struct.pack("<3f", *value) for value in positions)
    normalBytes = b"".join(struct.pack("<3f", *value) for value in normals)
    uvBytes = b"".join(struct.pack("<2f", *value) for value in uvs)
    indexBytes = b"".join(struct.pack("<I", value) for value in indices)

    views = []
    offset = 0
    payload = b""
    for data, target in ((positionBytes, 34962), (normalBytes, 34962), (uvBytes, 34962), (indexBytes, 34963)):
        views.append({"buffer": 0, "byteOffset": offset, "byteLength": len(data), "target": target})
        payload += data
        offset += len(data)

    lowX = min(position[0] for position in positions)
    lowY = min(position[1] for position in positions)
    lowZ = min(position[2] for position in positions)
    highX = max(position[0] for position in positions)
    highY = max(position[1] for position in positions)
    highZ = max(position[2] for position in positions)

    gltf = {
        "asset": {"version": "2.0", "generator": "DXEngine flat ground tool"},
        "scene": 0,
        "scenes": [{"name": "FlatGround", "nodes": [0]}],
        "nodes": [{"name": "Ground", "mesh": 0}],
        "meshes": [{
            "name": "Ground",
            "primitives": [{
                "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
                "indices": 3,
                "material": 0,
                "mode": 4,
            }],
        }],
        "materials": [{
            "name": "Ground",
            "pbrMetallicRoughness": {
                "baseColorFactor": list(BASE_COLOR),
                "metallicFactor": 0.0,
                "roughnessFactor": ROUGHNESS,
            },
        }],
        "accessors": [
            {
                "bufferView": 0,
                "componentType": 5126,
                "count": len(positions),
                "type": "VEC3",
                "min": [lowX, lowY, lowZ],
                "max": [highX, highY, highZ],
            },
            {"bufferView": 1, "componentType": 5126, "count": len(normals), "type": "VEC3"},
            {"bufferView": 2, "componentType": 5126, "count": len(uvs), "type": "VEC2"},
            {"bufferView": 3, "componentType": 5125, "count": len(indices), "type": "SCALAR"},
        ],
        "bufferViews": views,
        "buffers": [{"uri": "FlatGround.bin", "byteLength": len(payload)}],
    }

    output = arguments.output
    output.mkdir(parents=True, exist_ok=True)
    (output / "FlatGround.gltf").write_text(json.dumps(gltf, indent=2), encoding="utf-8")
    (output / "FlatGround.bin").write_bytes(payload)

    print(f"{output}: {SIZE_KM:g} km square, {CELLS}x{CELLS} cells, "
          f"{len(positions)} vertices, {len(indices) // 3} triangles, {len(payload)} bytes")


if __name__ == "__main__":
    main()
