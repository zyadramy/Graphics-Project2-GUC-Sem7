"""[SC3] Writes the room shells (floor, 4 walls, ceiling, window panel) as small .obj files.

Each piece is a thin box with its own normals and UVs, so it loads through src/model/model.h like the
furniture (the world stays built from imported models, p1). The textures are Poly Haven's (CC0), listed
on the sheet's Assets tab (R-01 to R-09).

Where things go (metres, OpenGL axes: x right, y up, z toward the front wall):
- The room's inside is exactly the Scene's room box: the floor's top at y = 0, the walls' inner faces on
  roomMin.x / roomMax.x / roomMin.z / roomMax.z, the ceiling's underside at the room's height. Every
  piece is 0.1 m thick and grows outward, so the walkable area and the Top/Front/Side framing stay right.
- The UVs repeat each texture once per its real size (e.g. 2 m for wood_floor_worn), so the planks
  and the wallpaper have their real size on screen.
- The window panel is a wooden frame around a dark blue pane that glows faintly. It sits 1-3 cm in
  front of the wall, so it doesn't flicker against it (z-fighting). There's no hole: with no shadows the
  wall doesn't block the moonlight anyway.

Usage (from the repo root):
    python tools/make_room_shell.py              writes the .obj and .mtl files
    python tools/make_room_shell.py --textures   also downloads the 1k colour maps from Poly Haven
"""

import os
import sys
import urllib.request

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "models")
T = 0.1  # thickness of every piece, outward from the room

# Poly Haven textures: name -> real size in metres (from api.polyhaven.com/info/<name>)
TEXTURE_SIZE = {
    "wood_floor_worn": 2.0, "decrepit_wallpaper": 2.5, "ceiling_interior": 2.0, "dark_wooden_planks": 2.0,
    "old_wood_floor": 3.0, "peeling_painted_wall": 1.8, "worn_cracked_plaster": 1.8, "white_planks_clean": 1.8,
}

# The two rooms. window = (z from, z to, y from, y to) on the left wall (x = xmin).
ROOMS = {
    "RoomShell_LivingRoom": dict(  # Scene 1: docs/layouts/scene1_living_room_layout.md (ART1)
        xmin=-3.0, xmax=3.0, zmin=-2.5, zmax=2.5, height=2.8,
        floor="wood_floor_worn", walls="decrepit_wallpaper", ceiling="ceiling_interior",
        frame="dark_wooden_planks", window=(0.23, 1.07, 0.95, 2.15),
        extras={},  # extra boxes: name -> dict(texture, centre=(x, z), size=(x, z, y)), bottom-centred
    ),
    "RoomShell_Bedroom": dict(  # Scene 2: docs/layouts/scene2_bedroom_layout.md (ART2)
        xmin=-2.5, xmax=2.5, zmin=-2.0, zmax=2.0, height=2.8,
        floor="old_wood_floor", walls="peeling_painted_wall", ceiling="worn_cracked_plaster",
        frame="white_planks_clean", window=(0.5, 1.5, 1.0, 2.1),
        extras={},
    ),
}


class Obj:
    """One .obj file: boxes made of quads, each face with its own normal and world-space UVs."""

    def __init__(self, material):
        self.material = material
        self.lines = []
        self.v = self.vt = self.vn = 0
        self.groups = []  # (material, [face lines])

    def use(self, material):
        self.groups.append((material, []))

    def quad(self, corners, normal, uv_axes, size):
        """corners: 4 points counter-clockwise seen from the normal's side. uv_axes: which two
        coordinates (0 = x, 1 = y, 2 = z) give u and v, with a sign each. size: metres per repeat."""
        if not self.groups:
            self.use(self.material)
        base_v, base_vt = self.v, self.vt
        for p in corners:
            self.lines.append("v %.4f %.4f %.4f" % p)
            (ua, us), (va, vs) = uv_axes
            self.lines.append("vt %.4f %.4f" % (us * p[ua] / size, vs * p[va] / size))
        self.lines.append("vn %.1f %.1f %.1f" % normal)
        self.v += 4
        self.vt += 4
        self.vn += 1
        n = self.vn
        a, b, c, d = (base_v + i + 1 for i in range(4))
        ta, tb, tc, td = (base_vt + i + 1 for i in range(4))
        self.groups[-1][1].append("f %d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d" % (a, ta, n, b, tb, n, c, tc, n, d, td, n))

    def box(self, lo, hi, size):
        """An axis-aligned box from lo to hi. Walls get u along their length and v up; floors and
        ceilings get u along x and v along z."""
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        P = lambda x, y, z: (x, y, z)
        # +x and -x faces: u along z, v up
        self.quad([P(x1, y0, z1), P(x1, y0, z0), P(x1, y1, z0), P(x1, y1, z1)], (1, 0, 0), ((2, -1), (1, 1)), size)
        self.quad([P(x0, y0, z0), P(x0, y0, z1), P(x0, y1, z1), P(x0, y1, z0)], (-1, 0, 0), ((2, 1), (1, 1)), size)
        # +z and -z faces: u along x, v up
        self.quad([P(x0, y0, z1), P(x1, y0, z1), P(x1, y1, z1), P(x0, y1, z1)], (0, 0, 1), ((0, 1), (1, 1)), size)
        self.quad([P(x1, y0, z0), P(x0, y0, z0), P(x0, y1, z0), P(x1, y1, z0)], (0, 0, -1), ((0, -1), (1, 1)), size)
        # +y and -y faces: u along x, v along z
        self.quad([P(x0, y1, z1), P(x1, y1, z1), P(x1, y1, z0), P(x0, y1, z0)], (0, 1, 0), ((0, 1), (2, -1)), size)
        self.quad([P(x0, y0, z0), P(x1, y0, z0), P(x1, y0, z1), P(x0, y0, z1)], (0, -1, 0), ((0, 1), (2, 1)), size)

    def save(self, path, mtllib):
        with open(path, "w", newline="\n") as f:
            f.write("# [SC3] Written by tools/make_room_shell.py; run it again rather than editing this file.\n")
            f.write("mtllib %s\n" % mtllib)
            f.write("\n".join(self.lines) + "\n")
            for material, faces in self.groups:
                f.write("usemtl %s\n" % material)
                f.write("\n".join(faces) + "\n")


def write_mtl(path, textures):
    with open(path, "w", newline="\n") as f:
        f.write("# [SC3] Written by tools/make_room_shell.py. Kd 1 and d 1: the texture gives the colour, no glass.\n")
        for name in textures:
            f.write("\nnewmtl %s\nKd 1.0 1.0 1.0\nd 1.0\nmap_Kd textures/%s_diff_1k.jpg\n" % (name, name))
        # The window's pane: dark blue, no texture, a faint glow (Ke x Kd) as if moonlight shines through.
        f.write("\nnewmtl window_pane\nKd 0.10 0.14 0.28\nKe 0.8 0.8 0.8\nd 1.0\n")


def make_room(folder, r):
    out = os.path.join(ROOT, folder)
    os.makedirs(os.path.join(out, "textures"), exist_ok=True)
    x0, x1, z0, z1, h = r["xmin"], r["xmax"], r["zmin"], r["zmax"], r["height"]
    size = TEXTURE_SIZE

    pieces = {}
    o = Obj(r["floor"]); o.box((x0, -T, z0), (x1, 0.0, z1), size[r["floor"]]); pieces["floor"] = o
    o = Obj(r["ceiling"]); o.box((x0, h, z0), (x1, h + T, z1), size[r["ceiling"]]); pieces["ceiling"] = o
    # The side walls run the full depth (corners included); the back and front walls fit between them.
    w = r["walls"]
    o = Obj(w); o.box((x0 - T, -T, z0 - T), (x0, h + T, z1 + T), size[w]); pieces["wall_left"] = o
    o = Obj(w); o.box((x1, -T, z0 - T), (x1 + T, h + T, z1 + T), size[w]); pieces["wall_right"] = o
    o = Obj(w); o.box((x0, -T, z0 - T), (x1, h + T, z0), size[w]); pieces["wall_back"] = o
    o = Obj(w); o.box((x0, -T, z1), (x1, h + T, z1 + T), size[w]); pieces["wall_front"] = o

    # The window panel on the left wall: 4 frame bars (6 cm wide, 4 cm deep) and the pane behind them.
    wz0, wz1, wy0, wy1 = r["window"]
    bar, depth = 0.06, 0.04
    fx0, fx1 = x0 + 0.01, x0 + 0.01 + depth
    o = Obj(r["frame"])
    fs = size[r["frame"]]
    o.box((fx0, wy0, wz0), (fx1, wy0 + bar, wz1), fs)                       # bottom
    o.box((fx0, wy1 - bar, wz0), (fx1, wy1, wz1), fs)                       # top
    o.box((fx0, wy0 + bar, wz0), (fx1, wy1 - bar, wz0 + bar), fs)           # back side
    o.box((fx0, wy0 + bar, wz1 - bar), (fx1, wy1 - bar, wz1), fs)           # front side
    mid = (wz0 + wz1) / 2
    o.box((fx0, wy0 + bar, mid - bar / 3), (fx1, wy1 - bar, mid + bar / 3), fs)  # middle bar
    o.use("window_pane")
    o.box((x0 + 0.005, wy0 + bar, wz0 + bar), (x0 + 0.02, wy1 - bar, wz1 - bar), 1.0)
    pieces["window"] = o

    for name, e in r["extras"].items():
        (cx, cz), (sx, sz, sy) = e["centre"], e["size"]
        o = Obj(e["texture"])
        o.box((cx - sx / 2, 0.0, cz - sz / 2), (cx + sx / 2, sy, cz + sz / 2), size[e["texture"]])
        pieces[name] = o

    textures = sorted({r["floor"], r["walls"], r["ceiling"], r["frame"]} | {e["texture"] for e in r["extras"].values()})
    write_mtl(os.path.join(out, "shell.mtl"), textures)
    for name, obj in pieces.items():
        obj.save(os.path.join(out, name + ".obj"), "shell.mtl")
    print("%s: %s" % (folder, ", ".join(n + ".obj" for n in pieces)))
    return out, textures


def download(out, textures):
    for name in textures:
        dst = os.path.join(out, "textures", name + "_diff_1k.jpg")
        if os.path.exists(dst):
            continue
        url = "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/%s/%s_diff_1k.jpg" % (name, name)
        print("downloading", url)
        urllib.request.urlretrieve(url, dst)


if __name__ == "__main__":
    for folder, room in ROOMS.items():
        out, textures = make_room(folder, room)
        if "--textures" in sys.argv:
            download(out, textures)
