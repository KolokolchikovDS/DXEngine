"""Builds a ground-less equirectangular sky from a Poly Haven HDRI.

The upper hemisphere (clouds, sun) stays untouched; everything below the horizon is
replaced by the sky colour sampled just above it, column by column, with a soft blend
across the horizon and a slight darkening towards the nadir.

Usage: python generate_sky_environment.py <source.hdr> <output.hdr> [preview.png]
"""

import struct
import sys
import zlib

import numpy as np


def read_hdr(path):
    """Radiance RGBE reader: flat scanlines and new-style RLE, vectorised with numpy."""
    with open(path, 'rb') as stream:
        while True:
            line = stream.readline()
            if not line or line.strip() == b'':
                break
        resolution = stream.readline().decode('ascii').split()
        height, width = int(resolution[1]), int(resolution[3])
        payload = np.frombuffer(stream.read(), dtype=np.uint8)

    rgbe = np.empty((height, width, 4), dtype=np.uint8)

    if resolution[0] == '-Y':          # top-down, the usual case
        rows = range(height)
    else:                              # bottom-up
        rows = reversed(range(height))

    position = 0
    for row in rows:
        if (position + 4 <= payload.size and payload[position] == 2 and payload[position + 1] == 2 and
                (int(payload[position + 2]) << 8 | int(payload[position + 3])) == width):
            position += 4
            for channel in range(4):
                column = 0
                while column < width:
                    count = int(payload[position])
                    position += 1
                    if count > 128:
                        rgbe[row, column:column + count - 128, channel] = payload[position]
                        position += 1
                        column += count - 128
                    else:
                        rgbe[row, column:column + count, channel] = payload[position:position + count]
                        position += count
                        column += count
        else:
            rgbe[row] = payload[position:position + width * 4].reshape(width, 4)
            position += width * 4

    return width, height, rgbe


def decode_rgbe(rgbe):
    rgb = rgbe[..., :3].astype(np.float32)
    exponent = rgbe[..., 3].astype(np.int32)
    scale = np.where(exponent == 0, 0.0, np.ldexp(1.0, exponent - (128 + 8)))
    return rgb * scale[..., None]


def encode_rgbe(rgb):
    maximum = rgb.max(axis=-1)
    mantissa, exponent = np.frexp(maximum)
    scale = mantissa * 256.0 / np.maximum(maximum, 1e-32)
    rgbe = np.empty(rgb.shape[:2] + (4,), dtype=np.uint8)
    rgbe[..., :3] = np.clip(rgb * scale[..., None], 0.0, 255.0).astype(np.uint8)
    rgbe[..., 3] = np.where(maximum < 1e-32, 0, exponent + 128).astype(np.uint8)
    return rgbe


def build_groundless(rgb, horizonFraction=0.5, blendFraction=0.045, nadirDarkening=0.08):
    height, width = rgb.shape[:2]
    horizon = int(round(height * horizonFraction))
    blend = max(1, int(round(height * blendFraction)))

    # One flat sky colour for the whole lower hemisphere. Averaging the blue dominant pixels
    # of the upper hemisphere keeps clouds, horizon haze and the sun's glare out of the fill,
    # which a plain median over the same band does not: heavy cloud cover drags it to grey.
    upper = rgb[:horizon].reshape(-1, 3)
    skyPixels = upper[upper[:, 2] > upper[:, 0] * 1.1]
    if skyPixels.shape[0] < 64:
        skyPixels = upper
    # Rank by the blue/red ratio, not by their difference: the difference is dominated by
    # bright hazy pixels and lands on pastel, the ratio picks the deep zenith blue.
    blueness = skyPixels[:, 2] / np.maximum(skyPixels[:, 0], 1e-4)
    threshold = np.percentile(blueness, 75)
    saturated = skyPixels[blueness >= threshold]
    fill = saturated.mean(axis=0)                                  # (3,)
    print('fill (linear rgb):', np.round(fill, 4))

    rows = np.arange(height).reshape(-1, 1, 1)
    depth = np.clip((rows - horizon) / float(max(1, height - horizon)), 0.0, 1.0)
    gradient = fill[None, None, :] * (1.0 - nadirDarkening * depth)

    result = rgb.copy()
    result[horizon:] = np.broadcast_to(gradient[horizon:], (height - horizon, width, 3))

    # Soft transition over the blend band so the horizon has no hard seam.
    for offset in range(blend):
        row = horizon - blend + offset
        if row < 0:
            continue
        weight = (offset + 1) / float(blend + 1)
        result[row] = rgb[row] * (1.0 - weight) + gradient[row] * weight

    return result


def write_hdr_flat(path, rgbe):
    height, width = rgbe.shape[:2]
    header = '#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y %d +X %d\n' % (height, width)
    payload = rgbe.tobytes()
    # A flat scanline whose first four bytes look like an RLE marker would be misread.
    for row in range(height):
        start = row * width * 4
        if payload[start] == 2 and payload[start + 1] == 2 and (payload[start + 2] << 8 | payload[start + 3]) == width:
            raise SystemExit('scanline %d starts with an RLE marker' % row)
    with open(path, 'wb') as stream:
        stream.write(header.encode('ascii'))
        stream.write(payload)


def apply_engine_tonemap(linear):
    """Mirrors Source/Shaders/Tonemap/Tonemap.hlsl: ACES on luminance, colour keeps its ratio."""
    luminance = np.maximum(linear @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32), 1e-6)
    x = luminance
    tonemapped = np.clip((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0)
    return linear * (tonemapped / luminance)[..., None]


def write_preview(path, rgb, exposure=1.0):
    height, width = rgb.shape[:2]
    tone = np.clip(apply_engine_tonemap(rgb * exposure), 0.0, 1.0) ** (1.0 / 2.2)
    data = (tone * 255.0 + 0.5).astype(np.uint8)

    raw = np.zeros((height, width * 3 + 1), dtype=np.uint8)
    raw[:, 1:] = data.reshape(height, width * 3)

    def chunk(tag, payload):
        return (struct.pack('>I', len(payload)) + tag + payload +
                struct.pack('>I', zlib.crc32(tag + payload) & 0xFFFFFFFF))

    png = b'\x89PNG\r\n\x1a\n'
    png += chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(raw.tobytes(), 6))
    png += chunk(b'IEND', b'')
    with open(path, 'wb') as stream:
        stream.write(png)
    print('preview:', path, width, 'x', height)


def main():
    source, output = sys.argv[1], sys.argv[2]
    preview = sys.argv[3] if len(sys.argv) > 3 else None

    width, height, rgbe = read_hdr(source)
    print('source:', source, width, 'x', height)
    rgb = decode_rgbe(rgbe)
    result = build_groundless(rgb)
    write_hdr_flat(output, encode_rgbe(result))
    print('wrote:', output)
    if preview:
        write_preview(preview, result, 1.0)


if __name__ == '__main__':
    main()
