# -*- coding: utf-8 -*-
"""Procedural generator for the original Experiment 3 sample model "Aether Beacon".

The beacon is a sci-fi relay tower assembled from lathed shells, tori, boxes,
spheres and rods - no external dependencies.
Usage: python gen_model.py   -> assets/aether_beacon.obj + assets/aether_beacon.mtl
"""
import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.join(HERE, "assets")
os.makedirs(ASSETS, exist_ok=True)
PI = math.pi


class Mesh:
    def __init__(self):
        self.v, self.vt, self.vn = [], [], []
        self.groups, self.mat_order = {}, []

    def node(self, p, n, uv=(0.0, 0.0)):
        self.v.append(p); self.vt.append(uv); self.vn.append(n)
        k = len(self.v)
        return (k, k, k)

    def face(self, mat, corners):
        if mat not in self.groups:
            self.groups[mat] = []; self.mat_order.append(mat)
        self.groups[mat].append(corners)

    def quad(self, mat, a, b, c, d):
        self.face(mat, (a, b, c, d))

    def tri(self, mat, a, b, c):
        self.face(mat, (a, b, c))


def norm3(x, y, z):
    l = math.sqrt(x * x + y * y + z * z)
    return (0.0, 1.0, 0.0) if l < 1e-12 else (x / l, y / l, z / l)


def lathe(m, profile, mat, segs=56, cx=0.0, cz=0.0):
    """Revolve profile [(r,y),...] (bottom->top) around +Y at (cx,cz). r==0 poles."""
    rings = []
    n = len(profile)
    for idx, (r, y) in enumerate(profile):
        if r < 1e-9:
            rings.append(([m.node((cx, y, cz), (0.0, 1.0 if idx > 0 else -1.0, 0.0))], 0.0))
            continue
        prev = profile[idx - 1] if idx > 0 else profile[idx]
        nxt = profile[idx + 1] if idx + 1 < n else profile[idx]
        dr, dy = nxt[0] - prev[0], nxt[1] - prev[1]
        nr, ny = dy, -dr
        if nr == 0 and ny == 0:
            nr, ny = 1.0, 0.0
        if nr < 0 and abs(dr) < 1e-9:
            nr = -nr
        row = []
        for i in range(segs):
            a = 2.0 * PI * i / segs
            ca, sa = math.cos(a), math.sin(a)
            nn = norm3(nr * ca, ny, nr * sa)
            row.append(m.node((cx + r * ca, y, cz + r * sa), nn,
                              (i / float(segs), (y - profile[0][1]) / max(1e-6, profile[-1][1] - profile[0][1]))))
        rings.append((row, r))
    for k in range(n - 1):
        ra, rra = rings[k]
        rb, rrb = rings[k + 1]
        for i in range(segs):
            j = (i + 1) % segs
            if rra < 1e-9 and rrb < 1e-9:
                continue
            if rra < 1e-9:
                m.tri(mat, ra[0], rb[j], rb[i])
            elif rrb < 1e-9:
                m.tri(mat, ra[i], ra[j], rb[0])
            else:
                m.quad(mat, ra[i], ra[j], rb[j], rb[i])


def torus(m, major_r, minor_r, mat, y=0.0, segs_u=48, segs_v=12, cx=0.0, cz=0.0):
    grid = []
    for i in range(segs_u):
        u = 2.0 * PI * i / segs_u
        cu, su = math.cos(u), math.sin(u)
        row = []
        for j in range(segs_v):
            v = 2.0 * PI * j / segs_v
            r = major_r + minor_r * math.cos(v)
            grid_row = (cx + r * cu, y + minor_r * math.sin(v), cz + r * su)
            row.append(m.node(grid_row, norm3(math.cos(v) * cu, math.sin(v), math.cos(v) * su)))
        grid.append(row)
    for i in range(segs_u):
        i2 = (i + 1) % segs_u
        for j in range(segs_v):
            j2 = (j + 1) % segs_v
            m.quad(mat, grid[i][j], grid[i][j2], grid[i2][j2], grid[i2][j])


def basis_from_dir(d, roll=0.0):
    ey = norm3(*d)
    ref = (0.0, 0.0, 1.0) if abs(ey[2]) < 0.9 else (1.0, 0.0, 0.0)
    ex = norm3(ey[1] * ref[2] - ey[2] * ref[1],
               ey[2] * ref[0] - ey[0] * ref[2],
               ey[0] * ref[1] - ey[1] * ref[0])
    ez = (ex[1] * ey[2] - ex[2] * ey[1],
          ex[2] * ey[0] - ex[0] * ey[2],
          ex[0] * ey[1] - ex[1] * ey[0])
    if roll:
        c, s = math.cos(roll), math.sin(roll)
        ex, ez = (ex[0] * c + ez[0] * s, ex[1] * c + ez[1] * s, ex[2] * c + ez[2] * s), \
                 (ez[0] * c - ex[0] * s, ez[1] * c - ex[1] * s, ez[2] * c - ex[2] * s)
    return ex, ey, ez


def box(m, size, mat, center=(0.0, 0.0, 0.0), basis=None):
    sx, sy, sz = size[0] * 0.5, size[1] * 0.5, size[2] * 0.5
    ex, ey, ez = basis if basis else ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
    cx, cy, cz = center

    def P(x, y, z):
        return (cx + ex[0] * x + ey[0] * y + ez[0] * z,
                cy + ex[1] * x + ey[1] * y + ez[1] * z,
                cz + ex[2] * x + ey[2] * y + ez[2] * z)

    faces = [
        ((1, 0, 0), [(sx, -sy, sz), (sx, -sy, -sz), (sx, sy, -sz), (sx, sy, sz)]),
        ((-1, 0, 0), [(-sx, -sy, -sz), (-sx, -sy, sz), (-sx, sy, sz), (-sx, sy, -sz)]),
        ((0, 1, 0), [(-sx, sy, sz), (sx, sy, sz), (sx, sy, -sz), (-sx, sy, -sz)]),
        ((0, -1, 0), [(-sx, -sy, -sz), (sx, -sy, -sz), (sx, -sy, sz), (-sx, -sy, sz)]),
        ((0, 0, 1), [(-sx, -sy, sz), (sx, -sy, sz), (sx, sy, sz), (-sx, sy, sz)]),
        ((0, 0, -1), [(sx, -sy, -sz), (-sx, -sy, -sz), (-sx, sy, -sz), (sx, sy, -sz)]),
    ]
    for nl, corners in faces:
        nn = (ex[0] * nl[0] + ey[0] * nl[1] + ez[0] * nl[2],
              ex[1] * nl[0] + ey[1] * nl[1] + ez[1] * nl[2],
              ex[2] * nl[0] + ey[2] * nl[1] + ez[2] * nl[2])
        ids = [m.node(P(*c), nn) for c in corners]
        m.quad(mat, ids[0], ids[1], ids[2], ids[3])


def sphere(m, radius, mat, center=(0.0, 0.0, 0.0), rings=16, segs=28):
    cx, cy, cz = center
    grid = []
    for i in range(rings + 1):
        phi = PI * i / rings
        row = []
        for j in range(segs):
            th = 2.0 * PI * j / segs
            nx, ny, nz = math.sin(phi) * math.cos(th), math.cos(phi), math.sin(phi) * math.sin(th)
            row.append(m.node((cx + radius * nx, cy + radius * ny, cz + radius * nz),
                              (nx, ny, nz), (j / float(segs), 1.0 - i / float(rings))))
        grid.append(row)
    for i in range(rings):
        for j in range(segs):
            j2 = (j + 1) % segs
            m.quad(mat, grid[i][j], grid[i + 1][j], grid[i + 1][j2], grid[i][j2])


def crystal(m, radius, height, mat, center=(0.0, 0.0, 0.0), segs=8):
    cx, cy, cz = center
    bot = m.node((cx, cy - height * 0.5, cz), (0.0, -1.0, 0.0))
    top = m.node((cx, cy + height * 0.5, cz), (0.0, 1.0, 0.0))
    ring = []
    for i in range(segs):
        a = 2.0 * PI * i / segs
        ring.append((cx + radius * math.cos(a), cy, cz + radius * math.sin(a)))
    for i in range(segs):
        j = (i + 1) % segs
        p0, p1 = ring[i], ring[j]
        amid = 2.0 * PI * (i + 0.5) / segs
        n1 = norm3(math.cos(amid), -radius / height, math.sin(amid))
        a0, a1 = m.node(p0, n1), m.node(p1, n1)
        m.tri(mat, bot, a1, a0)
        n2 = norm3(math.cos(amid), radius / height, math.sin(amid))
        b0, b1 = m.node(p0, n2), m.node(p1, n2)
        m.tri(mat, top, b0, b1)


def rod(m, p0, p1, radius, mat, segs=8):
    ex, ey, ez = basis_from_dir((p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]))
    ring0, ring1 = [], []
    for i in range(segs):
        a = 2.0 * PI * i / segs
        off = (ex[0] * math.cos(a) + ez[0] * math.sin(a),
               ex[1] * math.cos(a) + ez[1] * math.sin(a),
               ex[2] * math.cos(a) + ez[2] * math.sin(a))
        n = norm3(*off)
        ring0.append(m.node((p0[0] + radius * off[0], p0[1] + radius * off[1], p0[2] + radius * off[2]), n))
        ring1.append(m.node((p1[0] + radius * off[0], p1[1] + radius * off[1], p1[2] + radius * off[2]), n))
    for i in range(segs):
        j = (i + 1) % segs
        m.quad(mat, ring0[i], ring0[j], ring1[j], ring1[i])


def dish(m, center, tilt, mat):
    """Shallow parabolic dish whose axis is tilted around Z by 'tilt'."""
    ct, st = math.cos(tilt), math.sin(tilt)
    ax = (st, ct, 0.0)
    au = (ct, -st, 0.0)
    av = (0.0, 0.0, 1.0)
    prof = [(0.0, 0.0), (0.10, 0.025), (0.20, 0.09), (0.27, 0.17), (0.27, 0.19)]
    segs = 28
    rings = []
    for (r, h) in prof:
        if r < 1e-9:
            rings.append(([m.node(center, (-ax[0], -ax[1], -ax[2]))], 0.0))
            continue
        row = []
        for k in range(segs):
            ang = 2.0 * PI * k / segs
            ca2, sa2 = math.cos(ang), math.sin(ang)
            nn = norm3(-ax[0] * 0.35 + au[0] * ca2 + av[0] * sa2,
                       -ax[1] * 0.35 + au[1] * ca2 + av[1] * sa2,
                       -ax[2] * 0.35 + au[2] * ca2 + av[2] * sa2)
            p = (center[0] + ax[0] * h + au[0] * r * ca2 + av[0] * r * sa2,
                 center[1] + ax[1] * h + au[1] * r * ca2 + av[1] * r * sa2,
                 center[2] + ax[2] * h + au[2] * r * ca2 + av[2] * r * sa2)
            row.append(m.node(p, nn))
        rings.append((row, r))
    for k in range(len(prof) - 1):
        ra, rra = rings[k]
        rb, rrb = rings[k + 1]
        for i in range(segs):
            j = (i + 1) % segs
            if rra < 1e-9:
                m.tri(mat, ra[0], rb[i], rb[j])
            else:
                m.quad(mat, ra[i], ra[j], rb[j], rb[i])
    t0 = tuple(center[d] + ax[d] * 0.08 for d in range(3))
    t1 = tuple(center[d] + ax[d] * 0.34 for d in range(3))
    rod(m, t0, t1, 0.018, "brass", segs=6)
    sphere(m, 0.045, "beacon", center=t1, rings=8, segs=12)


def build():
    m = Mesh()
    # 1. stepped foundation plinth
    lathe(m, [(0.0, 0.0), (1.32, 0.0), (1.32, 0.10), (1.22, 0.10), (1.22, 0.22),
              (1.02, 0.22), (1.02, 0.44), (0.86, 0.44), (0.86, 0.50), (0.0, 0.50)], "graphite", segs=64)
    lathe(m, [(0.86, 0.50), (1.00, 0.50), (1.00, 0.56), (0.86, 0.56)], "steel", segs=64)

    # 2. six angled buttress feet around the plinth
    for i in range(6):
        a = 2.0 * PI * i / 6 + PI / 18
        ca, sa = math.cos(a), math.sin(a)
        basis = basis_from_dir((ca, 0.0, sa))
        box(m, (0.16, 0.42, 0.34), "steel", (1.12 * ca, 0.19, 1.12 * sa), basis)
        box(m, (0.20, 0.05, 0.40), "brass", (1.06 * ca, 0.025, 1.06 * sa), basis)

    # 3. main tapered shaft with glowing cooling rings
    lathe(m, [(0.0, 0.56), (0.66, 0.56), (0.66, 0.72), (0.58, 0.90), (0.52, 1.50),
              (0.50, 1.56), (0.50, 2.10), (0.44, 2.20), (0.44, 2.60), (0.36, 2.74),
              (0.0, 2.74)], "graphite", segs=64)
    for y, r in ((1.03, 0.545), (1.72, 0.475), (2.40, 0.405)):
        torus(m, r, 0.045, "reactor", y=y, segs_u=64, segs_v=12)

    # 4. vertical copper ribs on the lower shaft
    for i in range(8):
        a = 2.0 * PI * i / 8 + PI / 8
        ca, sa = math.cos(a), math.sin(a)
        box(m, (0.055, 1.55, 0.11), "copper", (0.505 * ca, 1.56, 0.505 * sa), basis_from_dir((ca, 0.0, sa)))

    # 5. mid platform with railing
    lathe(m, [(0.0, 2.74), (0.80, 2.74), (0.86, 2.80), (0.86, 2.90), (0.78, 2.90),
              (0.60, 2.90), (0.60, 3.00), (0.0, 3.00)], "steel", segs=64)
    torus(m, 0.86, 0.035, "brass", y=2.86, segs_u=64, segs_v=10)
    for i in range(12):
        a = 2.0 * PI * i / 12
        ca, sa = math.cos(a), math.sin(a)
        rod(m, (0.82 * ca, 2.90, 0.82 * sa), (0.82 * ca, 3.24, 0.82 * sa), 0.022, "brass", segs=6)
    torus(m, 0.82, 0.028, "brass", y=3.24, segs_u=64, segs_v=8)

    # 6. upper drum
    lathe(m, [(0.0, 3.00), (0.48, 3.00), (0.48, 3.10), (0.42, 3.14), (0.42, 3.42),
              (0.52, 3.50), (0.52, 3.60), (0.36, 3.68), (0.0, 3.68)], "graphite", segs=48)
    torus(m, 0.47, 0.05, "steel", y=3.30, segs_u=48, segs_v=12)

    # 7. reactor core sphere inside a four-arm cage
    sphere(m, 0.34, "reactor", (0.0, 3.98, 0.0), rings=20, segs=36)
    for i in range(4):
        a = 2.0 * PI * i / 4 + PI / 4
        ca, sa = math.cos(a), math.sin(a)
        rod(m, (0.52 * ca, 3.60, 0.52 * sa), (0.58 * ca, 3.82, 0.58 * sa), 0.045, "brass", segs=8)
        rod(m, (0.58 * ca, 3.82, 0.58 * sa), (0.50 * ca, 4.06, 0.50 * sa), 0.045, "brass", segs=8)
        rod(m, (0.50 * ca, 4.06, 0.50 * sa), (0.30 * ca, 4.24, 0.30 * sa), 0.045, "brass", segs=8)
    torus(m, 0.60, 0.035, "steel", y=3.98, segs_u=64, segs_v=10)
    torus(m, 0.66, 0.022, "reactor", y=4.10, segs_u=64, segs_v=8)

    # 8. two tilted sensor dishes on the mid platform
    for sgn in (-1.0, 1.0):
        cx, cz = 0.42 * sgn, 0.64
        box(m, (0.20, 0.10, 0.20), "steel", (cx, 3.05, cz))
        dish(m, (cx + 0.06 * sgn, 3.24, cz + 0.06), 0.55 * sgn, "steel")

    # 9. top mast and faceted beacon crystal
    lathe(m, [(0.0, 4.24), (0.18, 4.24), (0.18, 4.34), (0.10, 4.40), (0.10, 4.72),
              (0.06, 4.78), (0.0, 4.78)], "steel", segs=32)
    crystal(m, 0.20, 0.62, "beacon", (0.0, 4.60, 0.0), segs=8)
    rod(m, (0.0, 4.84, 0.0), (0.0, 5.25, 0.0), 0.025, "brass", segs=8)
    sphere(m, 0.06, "beacon", (0.0, 5.28, 0.0), rings=10, segs=16)

    # 10. four outer antenna fin arrays around the core
    for i in range(4):
        a = 2.0 * PI * i / 4
        ca, sa = math.cos(a), math.sin(a)
        basis = basis_from_dir((ca, 0.0, sa))
        box(m, (0.06, 0.95, 0.30), "panel", (0.78 * ca, 3.70, 0.78 * sa), basis)
        box(m, (0.09, 0.10, 0.36), "brass", (0.78 * ca, 4.18, 0.78 * sa), basis)
        box(m, (0.09, 0.10, 0.36), "brass", (0.78 * ca, 3.22, 0.78 * sa), basis)
        rod(m, (0.66 * ca, 3.24, 0.66 * sa), (0.78 * ca, 3.24, 0.78 * sa), 0.03, "steel", segs=6)

    # 11. three pressure tanks around the base
    for i in range(3):
        a = 2.0 * PI * i / 3 + PI / 6
        cx, cz = 1.55 * math.cos(a), 1.55 * math.sin(a)
        lathe(m, [(0.0, 0.0), (0.30, 0.0), (0.30, 0.06), (0.0, 0.06)], "graphite", segs=20, cx=cx, cz=cz)
        lathe(m, [(0.0, 0.06), (0.20, 0.08), (0.26, 0.26), (0.26, 0.62), (0.20, 0.80),
                  (0.08, 0.88), (0.08, 0.94), (0.0, 0.94)], "panel", segs=28, cx=cx, cz=cz)
        torus(m, 0.205, 0.028, "reactor", y=0.40, segs_u=28, segs_v=8, cx=cx, cz=cz)
        torus(m, 0.205, 0.028, "reactor", y=0.52, segs_u=28, segs_v=8, cx=cx, cz=cz)
        rod(m, (cx * 0.75, 0.62, cz * 0.75), (0.55 * math.cos(a), 0.95, 0.55 * math.sin(a)),
            0.028, "copper", segs=6)
    return m


MATERIALS = [
    ("steel",    (0.50, 0.55, 0.62), (0.85, 0.88, 0.92), 96.0,  (0.00, 0.00, 0.00)),
    ("graphite", (0.13, 0.15, 0.19), (0.35, 0.38, 0.45), 48.0,  (0.00, 0.00, 0.00)),
    ("brass",    (0.86, 0.62, 0.22), (0.95, 0.82, 0.50), 120.0, (0.00, 0.00, 0.00)),
    ("copper",   (0.70, 0.36, 0.20), (0.80, 0.60, 0.42), 64.0,  (0.00, 0.00, 0.00)),
    ("panel",    (0.12, 0.34, 0.52), (0.45, 0.60, 0.75), 64.0,  (0.00, 0.00, 0.00)),
    ("reactor",  (0.15, 0.72, 0.92), (1.00, 1.00, 1.00), 160.0, (0.10, 0.62, 0.86)),
    ("beacon",   (0.95, 0.42, 0.16), (1.00, 0.80, 0.55), 180.0, (0.92, 0.34, 0.08)),
]


def write_mtl(path):
    lines = ["# Aether Beacon - procedural sample materials (generated by gen_model.py)", ""]
    for name, kd, ks, ns, ke in MATERIALS:
        lines += ["newmtl %s" % name,
                  "Ka %.4f %.4f %.4f" % tuple(c * 0.4 for c in kd),
                  "Kd %.4f %.4f %.4f" % kd,
                  "Ks %.4f %.4f %.4f" % ks,
                  "Ns %.2f" % ns]
        if any(c > 0.0 for c in ke):
            lines.append("Ke %.4f %.4f %.4f" % ke)
        lines.append("")
    open(path, "w", encoding="utf-8").write("\n".join(lines))


def write_obj(mesh, path):
    out = ["# Aether Beacon - original sample model for Experiment 3 (generated by gen_model.py)",
           "mtllib aether_beacon.mtl", "o AetherBeacon"]
    for p in mesh.v:
        out.append("v %.5f %.5f %.5f" % p)
    for uv in mesh.vt:
        out.append("vt %.4f %.4f" % uv)
    for n in mesh.vn:
        out.append("vn %.5f %.5f %.5f" % n)
    for mat in mesh.mat_order:
        out.extend(["g %s" % mat, "usemtl %s" % mat])
        for corners in mesh.groups[mat]:
            out.append("f " + " ".join("%d/%d/%d" % c for c in corners))
    open(path, "w", encoding="utf-8").write("\n".join(out) + "\n")


if __name__ == "__main__":
    mesh = build()
    write_mtl(os.path.join(ASSETS, "aether_beacon.mtl"))
    write_obj(mesh, os.path.join(ASSETS, "aether_beacon.obj"))
    tris = sum(len(f) - 2 for faces in mesh.groups.values() for f in faces)
    print("vertices=%d faces=%d triangles=%d materials=%d" % (
        len(mesh.v), sum(len(f) for f in mesh.groups.values()), tris, len(mesh.groups)))
