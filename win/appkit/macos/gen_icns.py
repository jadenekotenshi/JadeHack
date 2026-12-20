#!/usr/bin/env python3
"""Write JadeHack.icns, the macOS application icon: the same 48x48 sprite the
OPENSTEP and GNUstep icons are made from (../openstep/JadeHack-src.tiff), here in
its original colours.

    python3 gen_icns.py            # run in this directory; needs iconutil (macOS)

The sprite is scaled by whole numbers (nearest neighbour) and centred on a
transparent square, so the pixels stay sharp; the 16 and 32 pixel sizes, smaller
than the sprite, are averaged down.  JadeHack.icns is checked in, so building the
app needs neither this script nor iconutil.
"""
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(here, '..', 'openstep'))
import gen_icon                                    # read_source() lives there

W = gen_icon.W


def png(size, rows):
    raw = b''.join(b'\0' + bytes(c for p in row for c in p) for row in rows)
    def chunk(t, d):
        c = struct.pack('>I', len(d)) + t + d
        return c + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', size, size, 8, 6, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def render(cv, size):
    if size < W:                                   # average blocks, weighting by alpha
        rows = []
        for y in range(size):
            row = []
            for x in range(size):
                x0, x1 = x * W // size, max(x * W // size + 1, (x + 1) * W // size)
                y0, y1 = y * W // size, max(y * W // size + 1, (y + 1) * W // size)
                acc = [0, 0, 0, 0]
                n = 0
                for yy in range(y0, y1):
                    for xx in range(x0, x1):
                        r, g, b, a = cv.px[yy][xx]
                        acc[0] += r * a; acc[1] += g * a; acc[2] += b * a; acc[3] += a
                        n += 1
                a = acc[3]
                row.append((acc[0] // a, acc[1] // a, acc[2] // a, a // n) if a else (0, 0, 0, 0))
            rows.append(row)
        return rows
    k = size // W                                  # whole-number scale, centred
    pad = (size - k * W) // 2
    clear = (0, 0, 0, 0)
    rows = [[clear] * size for _ in range(pad)]
    for y in range(W):
        row = [clear] * pad
        for x in range(W):
            row.extend([cv.px[y][x]] * k)
        row.extend([clear] * (size - pad - k * W))
        rows.extend([row] * k)
    rows.extend([[clear] * size for _ in range(size - pad - k * W)])
    return rows


def main():
    cv = gen_icon.read_source(os.path.join(here, '..', 'openstep', 'JadeHack-src.tiff'))
    tmp = tempfile.mkdtemp()
    try:
        iconset = os.path.join(tmp, 'JadeHack.iconset')
        os.mkdir(iconset)
        for base in (16, 32, 128, 256, 512):
            for scale in (1, 2):
                name = 'icon_%dx%d%s.png' % (base, base, '@2x' if scale == 2 else '')
                size = base * scale
                open(os.path.join(iconset, name), 'wb').write(png(size, render(cv, size)))
        subprocess.check_call(['iconutil', '-c', 'icns', iconset, '-o', os.path.join(here, 'JadeHack.icns')])
    finally:
        shutil.rmtree(tmp)
    print("wrote JadeHack.icns (%d bytes)" % os.path.getsize(os.path.join(here, 'JadeHack.icns')))
    return 0


if __name__ == '__main__':
    sys.exit(main())
