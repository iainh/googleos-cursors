#!/usr/bin/env python3
"""Draws every cursor in a built theme onto one PNG for review.

Each cursor is shown at every size in the theme (the first frame of animated
ones), composited onto a light and a dark background, magnified with
nearest-neighbour scaling so single pixels stay visible. A red pixel marks
the hotspot when --hotspots is given.

Usage: preview.py THEME_DIR OUTPUT.png [--zoom N] [--hotspots]
"""

import argparse
import os
import struct

from PIL import Image, ImageDraw

BACKGROUNDS = [(255, 255, 255), (32, 33, 36)]  # light and dark surfaces


def read_xcursor(path):
    data = open(path, "rb").read()
    if data[:4] != b"Xcur":
        raise ValueError(f"{path}: not an Xcursor file")
    header_size, _, count = struct.unpack_from("<III", data, 4)
    images = []
    for i in range(count):
        _, _, position = struct.unpack_from("<III", data, header_size + 12 * i)
        width, height, hot_x, hot_y = struct.unpack_from("<IIII", data, position + 16)
        pixels = data[position + 36:position + 36 + width * height * 4]
        if all(image[0] != width for image in images):
            images.append((width, height, hot_x, hot_y, pixels))
    return images


def composite(width, height, pixels, background):
    """Premultiplied BGRA over an opaque background (source-over)."""
    out = bytearray()
    for i in range(0, len(pixels), 4):
        b, g, r, a = pixels[i:i + 4]
        rest = 255 - a
        out += bytes((bg * rest + 127) // 255 + c
                     for bg, c in zip(background, (r, g, b)))
    return Image.frombytes("RGB", (width, height), bytes(out))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("theme")
    parser.add_argument("output")
    parser.add_argument("--zoom", type=int, default=2)
    parser.add_argument("--hotspots", action="store_true")
    args = parser.parse_args()

    cursors_dir = os.path.join(args.theme, "cursors")
    names = sorted(n for n in os.listdir(cursors_dir)
                   if not os.path.islink(os.path.join(cursors_dir, n)))
    cursors = [(n, read_xcursor(os.path.join(cursors_dir, n))) for n in names]

    sizes = [image[0] for image in cursors[0][1]]
    pad = 6
    label_width = 190
    cell = max(sizes) * args.zoom + pad
    row_height = cell
    width = label_width + len(BACKGROUNDS) * sum(s * args.zoom + pad for s in sizes)
    sheet = Image.new("RGB", (width, row_height * len(cursors)), (255, 255, 255))
    draw = ImageDraw.Draw(sheet)

    for row, (name, images) in enumerate(cursors):
        y = row * row_height
        draw.text((4, y + 4), name, fill=(0, 0, 0))
        x = label_width
        for background in BACKGROUNDS:
            for w, h, hot_x, hot_y, pixels in images:
                tile = composite(w, h, pixels, background)
                if args.hotspots:
                    tile.putpixel((hot_x, hot_y), (255, 0, 0))
                tile = tile.resize((w * args.zoom, h * args.zoom), Image.NEAREST)
                sheet.paste(tile, (x, y))
                x += w * args.zoom + pad

    sheet.save(args.output)


if __name__ == "__main__":
    main()
