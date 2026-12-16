#!/usr/bin/env python3
"""Makes ui/fxlut.h: the two star masks the eye effects stamp (face.c fx_lut). 64 x 64 alpha, the star's circumradius is 30 texels.
Run: python3 tools/gen_fxlut.py   (needs numpy)"""
import math, sys
import numpy as np

N, SS = 64, 8  # texels, subsamples per texel side

def poly_star(n, r_out, r_in, rot):
    pts = []
    for k in range(2 * n):
        a = rot + k * math.pi / n
        r = r_out if k % 2 == 0 else r_in
        pts.append((r * math.cos(a), r * math.sin(a)))
    return np.array(pts)

def inside_poly(P, poly):
    x, y = P[..., 0], P[..., 1]
    ins = np.zeros(x.shape, bool)
    j = len(poly) - 1
    for i in range(len(poly)):
        xi, yi = poly[i]; xj, yj = poly[j]
        cond = ((yi > y) != (yj > y)) & (x < (xj - xi) * (y - yi) / (yj - yi + 1e-12) + xi)
        ins ^= cond
        j = i
    return ins

def dist_poly(P, poly):
    d = np.full(P.shape[:-1], 1e9)
    for i in range(len(poly)):
        a = poly[i]; b = poly[(i + 1) % len(poly)]
        ab = b - a
        t = np.clip(((P - a) @ ab) / (ab @ ab), 0, 1)
        q = a + t[..., None] * ab
        d = np.minimum(d, np.hypot(*(P - q).transpose(2, 0, 1)))
    return d

def raster(shape_fn):
    g = (np.arange(N * SS) + 0.5) / SS
    X, Y = np.meshgrid(g, g)
    P = np.stack([(X - N / 2) / 30.0, (Y - N / 2) / 30.0], -1)  # circumradius 1 = 30 texels
    m = shape_fn(P).astype(np.float64)
    m = m.reshape(N, SS, N, SS).mean(axis=(1, 3))
    return np.round(m * 255).astype(np.uint8)

# a four-point sparkle: sharp tips on the axes, straight concave sides
sp = poly_star(4, 1.0, 0.27, -math.pi / 2)
star4 = raster(lambda P: inside_poly(P, sp))
# a five-point star with rounded tips: the small star grown by a radius
rho = 0.075
st = poly_star(5, 0.98 - rho / math.sin(math.radians(18)) * 0.62, 0.40, -math.pi / 2)
star5 = raster(lambda P: inside_poly(P, st) | (dist_poly(P, st) < rho))

def c_array(name, a):
    rows = [", ".join(str(v) for v in a[r * N:(r + 1) * N]) for r in range(N)]
    return f"static const uint8_t {name}[FXN * FXN] = {{\n    " + ",\n    ".join(rows) + ",\n};\n"

with open("ui/fxlut.h", "w") as f:
    f.write("/* Made by tools/gen_fxlut.py: do not edit. The star masks face.c stamps as eye effects (64 x 64 alpha, circumradius 30 texels). */\n#pragma once\n#include <stdint.h>\n#define FXN 64\n\n")
    f.write(c_array("fx_lut_star4", star4.flatten()) + "\n" + c_array("fx_lut_star5", star5.flatten()))
if "--png" in sys.argv:
    from PIL import Image
    im = np.concatenate([star4, star5], 1)
    Image.fromarray(im).resize((im.shape[1] * 4, im.shape[0] * 4), Image.NEAREST).save("/home/claude/out/lut_preview.png")
print("ui/fxlut.h written", star4.sum() // 255, star5.sum() // 255)
