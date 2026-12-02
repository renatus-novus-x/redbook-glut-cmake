#!/usr/bin/env python3
"""Convert a binary PPM (P6) written by the EGL GLUT shim to PNG, and
print simple pixel statistics (non-background pixel count/ratio, number
of distinct colours) useful for comparing against window screenshots.

Pure stdlib (zlib + struct), so it works anywhere python3 does.

Usage: ppm2png.py input.ppm [output.png]
"""
import struct
import sys
import zlib
from collections import Counter


def read_ppm(path):
    with open(path, "rb") as f:
        data = f.read()
    # Parse the header: magic, width, height, maxval, single whitespace.
    parts = []
    i = 0
    while len(parts) < 4:
        while i < len(data) and data[i:i+1].isspace():
            i += 1
        if data[i:i+1] == b"#":
            while i < len(data) and data[i:i+1] != b"\n":
                i += 1
            continue
        j = i
        while j < len(data) and not data[j:j+1].isspace():
            j += 1
        parts.append(data[i:j])
        i = j
    i += 1  # single whitespace after maxval
    magic, w, h, maxval = parts[0], int(parts[1]), int(parts[2]), int(parts[3])
    if magic != b"P6" or maxval != 255:
        raise ValueError(f"unsupported PPM: {magic} maxval={maxval}")
    pixels = data[i:i + w * h * 3]
    if len(pixels) != w * h * 3:
        raise ValueError("truncated PPM pixel data")
    return w, h, pixels


def write_png(path, w, h, pixels):
    def chunk(tag, payload):
        c = struct.pack(">I", len(payload)) + tag + payload
        c += struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)
        return c

    raw = bytearray()
    stride = w * 3
    for y in range(h):
        raw.append(0)  # filter: none
        raw += pixels[y * stride:(y + 1) * stride]
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 6))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def stats(w, h, pixels):
    counts = Counter()
    stride = w * 3
    for off in range(0, len(pixels), 3):
        counts[pixels[off:off + 3]] += 1
    bg, bg_n = counts.most_common(1)[0]
    non_bg = w * h - bg_n
    print(f"size: {w}x{h}")
    print(f"background: rgb{tuple(bg)} x {bg_n} "
          f"({100.0 * bg_n / (w * h):.1f}%)")
    print(f"non-background pixels: {non_bg} "
          f"({100.0 * non_bg / (w * h):.2f}%)")
    print(f"distinct colours: {len(counts)}")
    top = counts.most_common(6)
    print("top colours: " + ", ".join(
        f"rgb{tuple(c)}x{n}" for c, n in top))
    # Bounding box of non-background pixels (row 0 = top of image).
    minx, miny, maxx, maxy = w, h, -1, -1
    for y in range(h):
        row = pixels[y * stride:(y + 1) * stride]
        for x in range(w):
            if row[x * 3:x * 3 + 3] != bg:
                if x < minx: minx = x
                if x > maxx: maxx = x
                if y < miny: miny = y
                if y > maxy: maxy = y
    if maxx >= 0:
        print(f"non-bg bbox: x {minx}..{maxx}, y {miny}..{maxy} "
              f"({maxx - minx + 1}x{maxy - miny + 1})")
    return counts


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    src = argv[1]
    dst = argv[2] if len(argv) > 2 else src.rsplit(".", 1)[0] + ".png"
    w, h, pixels = read_ppm(src)
    write_png(dst, w, h, pixels)
    print(f"{src} -> {dst}")
    stats(w, h, pixels)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
