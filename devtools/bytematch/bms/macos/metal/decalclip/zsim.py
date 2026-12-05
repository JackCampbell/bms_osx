#!/usr/bin/env python3
"""Lane bms-r13-decalclip: fp32 emulation of the static-prop vertex transform (model -> world -> clip, dp4 as
fp32 multiply-adds) for the cylinder_store label quad (local x 9.8) and the door panel behind it (local x 9.75).
Prints, per camera distance, the exact label-door depth gap and the fp32 depth error at the label corners, in
units of 2^-24 (the depth buffer step near 1.0)."""
import numpy as np, math, sys
f32 = np.float32
N, F = 7.0, 28400.0
ORG = (-13220.0, -10311.0, 4064.0)          # prop 669, yaw 90

def dp4(v, r, fma=True):
    acc = f32(0)
    for a, b in zip(v, r):
        acc = f32(np.float64(f32(a)) * np.float64(f32(b)) + np.float64(acc)) if fma else f32(acc + f32(f32(a) * f32(b)))
    return acc

def matrices(eye, pitch):
    # model (3x4): yaw 90 -> local x -> world +y, local y -> world -x
    M = np.array([[0, -1, 0, ORG[0]], [1, 0, 0, ORG[1]], [0, 0, 1, ORG[2]]], dtype=np.float64)
    p = math.radians(pitch)
    fwd = np.array([0, -math.cos(p), -math.sin(p)]); up = np.array([0, -math.sin(p), math.cos(p)]); right = np.cross(fwd, up)
    V = np.zeros((4, 4)); V[0, :3] = right; V[1, :3] = up; V[2, :3] = fwd; V[3, 3] = 1
    V[:3, 3] = -V[:3, :3] @ np.array(eye)
    A = F / (F - N); B = -N * F / (F - N)
    P = np.array([[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, A, B], [0, 0, 1, 0]])   # D3D style: z/w in [0,1]
    VP = (P.astype(np.float32) @ V.astype(np.float32)).astype(np.float32)    # CPU float matrices
    return M, VP, P @ V

def depth(local, M, VP, VPd, fma):
    l = list(local) + [1.0]
    w32 = [dp4(l, M[i], fma) for i in range(3)] + [f32(1)]
    c32 = [dp4(w32, VP[i], fma) for i in range(4)]
    wd = M @ np.array(l); cd = VPd @ np.append(wd, 1.0)
    return float(c32[2]) / float(c32[3]), cd[2] / cd[3], (cd[0] / cd[3], cd[1] / cd[3])

def bary(p, a, b, c):
    m = np.array([[a[0] - c[0], b[0] - c[0]], [a[1] - c[1], b[1] - c[1]]]); l = np.linalg.solve(m, np.array(p) - c)
    return l[0], l[1], 1 - l[0] - l[1]

STEP = 2.0 ** -24
label = [(9.8, -8, 48), (9.8, 8, 48), (9.8, 8, 60), (9.8, -8, 60)]
door = [(9.75, -15, 0), (9.75, 15, 0), (9.75, 15, 72), (9.75, -15, 72)]
for fma in (True, False):
    print('fp32 dp4 with %s' % ('fma' if fma else 'separate mul+add'))
    for d in range(300, 901, 50):
        eye = (-13220.0, -10301.2 + d, 4128.0)
        pitch = math.degrees(math.atan2(4128 - 4118, d))
        M, VP, VPd = matrices(eye, pitch)
        L = [depth(v, M, VP, VPd, fma) for v in label]
        D = [depth(v, M, VP, VPd, fma) for v in door]
        rows = []
        for (l32, ld, sp) in L:
            best = []
            for tri in ((0, 1, 2), (0, 2, 3)):
                a, b, c = (D[i] for i in tri)
                w = bary(sp, a[2], b[2], c[2])
                if min(w) >= -1e-6:
                    best.append((sum(wi * x[0] for wi, x in zip(w, (a, b, c))), sum(wi * x[1] for wi, x in zip(w, (a, b, c)))))
            d32, dd = best[0]
            rows.append(((dd - ld) / STEP, (d32 - l32) / STEP))
        exact = np.mean([r[0] for r in rows])
        print('  d=%3d  exact gap %5.1f steps   fp32 gap at corners %s' % (d, exact, ' '.join('%6.1f' % r[1] for r in rows)))
