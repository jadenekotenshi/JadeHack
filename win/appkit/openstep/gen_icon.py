#!/usr/bin/env python3
"""Write JadeHack.tiff, the application icon, in the layout NeXT's own tools write
(copied from /NextApps/Edit.app by way of Pilcrow's tools/gen_icon.py): one TIFF file
holding two 48x48 images, big-endian, uncompressed, with premultiplied alpha --

    image 1: 2 bits/sample, gray + alpha, planar
    image 2: 4 bits/sample, R G B A, chunky

from JadeHack-src.tiff, an ordinary 48x48 RGBA (premultiplied) TIFF made from the
game's Valkyrie tile.  Pure Python.

    python3 gen_icon.py            # run in this directory

The Workspace Manager takes the icon from an __ICON segment linked into the
executable (see ICONFLAGS in sys/unix/Makefile.src); this is the file that goes in
it, and the same file is placed in the application wrapper.
"""
import struct
import sys

W = H = 48


class Canvas:
    def __init__(self):
        self.px = [[(0, 0, 0, 0)] * W for _ in range(H)]


def read_source(path):
    d = open(path, 'rb').read()
    assert d[:2] == b'MM'
    off = struct.unpack('>I', d[4:8])[0]
    n = struct.unpack('>H', d[off:off + 2])[0]
    tags = {}
    for i in range(n):
        t, ty, c, v = struct.unpack('>HHII', d[off + 2 + i * 12:off + 14 + i * 12])
        tags[t] = (ty, c, v)
    assert tags[256][2] >> 16 == W and tags[257][2] >> 16 == H
    strip = tags[273][2]
    cv = Canvas()
    for y in range(H):
        for x in range(W):
            r, g, b, a = d[strip + (y * W + x) * 4: strip + (y * W + x) * 4 + 4]
            if a:                                  # the source is premultiplied
                r, g, b = min(255, r * 255 // a), min(255, g * 255 // a), min(255, b * 255 // a)
            cv.px[y][x] = (r, g, b, a)
    return cv


def gray2(c):
    r, g, b, a = c
    if a == 0:
        return 0, 0
    lum = 0.30 * r + 0.59 * g + 0.11 * b
    return min(3, int(lum / 255.0 * 3 + 0.5)), 3


def pack2(rows):                                   # rows of 2-bit values -> bytes, MSB first
    out = bytearray()
    for row in rows:
        for i in range(0, len(row), 4):
            v = 0
            for k in range(4):
                v = (v << 2) | row[i + k]
            out.append(v)
    return bytes(out)


def build_tiff(cv):
    g, a = [], []
    rgba = bytearray()
    for y in range(H):
        gr, ar = [], []
        for x in range(W):
            gv, av = gray2(cv.px[y][x])
            gr.append(gv)
            ar.append(av)
            r, gg, b, al = cv.px[y][x]
            if al == 0:
                r = gg = b = 0                     # premultiplied
            rgba.append(((r >> 4) << 4) | (gg >> 4))
            rgba.append(((b >> 4) << 4) | (al >> 4))
        g.append(gr)
        a.append(ar)
    gplane, aplane = pack2(g), pack2(a)
    assert len(gplane) == len(aplane) == 576 and len(rgba) == 4608

    def ifd(entries, next_ifd):
        # entries: (tag, type, count, value-or-offset), value already an int; SHORT values sit in the high half
        out = struct.pack('>H', len(entries))
        for tag, typ, cnt, val in entries:
            if isinstance(val, tuple):                # inline SHORTs (at most two fit)
                out += struct.pack('>HHI', tag, typ, cnt) + struct.pack('>HH', *val)
            elif typ == 3 and cnt == 1:
                out += struct.pack('>HHIHH', tag, typ, cnt, val, 0)
            else:
                out += struct.pack('>HHII', tag, typ, cnt, val)
        return out + struct.pack('>I', next_ifd)

    ifd1 = 8 + 576 * 2                             # 1160
    n_ent = 13
    ifd_len = 2 + n_ent * 12 + 4
    data1 = ifd1 + ifd_len                         # out-of-line values of image 1
    off_strip = data1                              # 2 x LONG  (strip offsets)
    off_cnt = data1 + 8                            # 2 x LONG  (strip byte counts)
    off_xr = data1 + 16
    off_yr = data1 + 24
    pix2 = data1 + 32                              # image 2 pixel data
    ifd2 = pix2 + len(rgba)
    data2 = ifd2 + ifd_len
    off_bps = data2                                # 4 x SHORT
    off_xr2 = data2 + 8
    off_yr2 = data2 + 16
    end = data2 + 24

    e1 = [(256, 3, 1, W), (257, 3, 1, H), (258, 3, 2, (2, 2)), (259, 3, 1, 1), (262, 3, 1, 1),
          (273, 4, 2, off_strip), (277, 3, 1, 2), (279, 4, 2, off_cnt), (282, 5, 1, off_xr),
          (283, 5, 1, off_yr), (284, 3, 1, 2), (296, 3, 1, 2), (32995, 3, 1, 1)]
    e2 = [(256, 3, 1, W), (257, 3, 1, H), (258, 3, 4, off_bps), (259, 3, 1, 1), (262, 3, 1, 2),
          (273, 4, 1, pix2), (277, 3, 1, 4), (279, 4, 1, len(rgba)), (282, 5, 1, off_xr2),
          (283, 5, 1, off_yr2), (284, 3, 1, 1), (296, 3, 1, 2), (32995, 3, 1, 1)]
    body1 = ifd(e1, ifd2)
    out = bytearray(b'MM' + struct.pack('>HI', 42, ifd1))
    out += gplane + aplane
    assert len(out) == ifd1
    out += body1
    out += struct.pack('>IIII', 8, 8 + 576, 576, 576)              # strip offsets, strip byte counts
    out += struct.pack('>IIII', 72 * 10000, 10000, 72 * 10000, 10000)  # 72 dpi x and y
    assert len(out) == pix2
    out += rgba
    assert len(out) == ifd2
    out += ifd(e2, 0)
    out += struct.pack('>HHHH', 4, 4, 4, 4)
    out += struct.pack('>IIII', 72 * 10000, 10000, 72 * 10000, 10000)
    assert len(out) == end
    return bytes(out)




def main():
    cv = read_source('JadeHack-src.tiff')
    data = build_tiff(cv)
    open('JadeHack.tiff', 'wb').write(data)
    print("wrote JadeHack.tiff (%d bytes)" % len(data))
    return 0


if __name__ == '__main__':
    sys.exit(main())
