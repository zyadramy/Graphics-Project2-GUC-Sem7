"""[OB1] Writes R-05, the hidden message behind the picture frame (S1-03).

It's a 0.50 x 0.36 m textured square for the living room's back wall, slightly smaller than the frame
(0.60 x 0.46 m), so the frame hides it until E slides the frame aside. The message is scrawled in dark
red on a grimy patch of wall, in the HUD's 5 x 7 dot letters, read from src/engine/Font.h.

Run it from the repo root (only the standard library is needed):
    python tools/make_hidden_message.py
It writes assets/models/HiddenMessage/hidden_message.obj, .mtl and .png. Change MESSAGE to change the words.
"""

import os
import random
import re
import struct
import zlib

MESSAGE = ["WE NEVER", "LEFT"]  # one string per line; only the letters Font.h has
WIDTH, HEIGHT = 512, 368          # pixels; the same shape as the 0.50 x 0.36 m square
SIZE = (0.50, 0.36)               # metres
DOT = 10                          # pixels per font dot
OUT = "assets/models/HiddenMessage"

BACKGROUND = (62, 50, 40)  # the grimy patch of wall
INK = (120, 12, 10)        # dried red


def read_glyphs(path="src/engine/Font.h"):
    """Font.h's glyphs as {letter: 7 rows of 5 '#'/'.' characters}."""
    text = open(path, encoding="utf-8").read()
    glyphs = {}
    for letter, rows in re.findall(r"\{'(\\?.)',\s*\{([^}]*)\}\}", text):
        glyphs[letter.replace("\\", "")] = re.findall(r'"([.#]{5})"', rows)
    return glyphs


def draw_message(pixels, glyphs, rng):
    """Draws each '#' dot as a slightly shaky blob, with a drip under some of the lowest dots."""
    line_height, line_gap = 7 * DOT, 3 * DOT
    total_height = len(MESSAGE) * line_height + (len(MESSAGE) - 1) * line_gap
    top = (HEIGHT - total_height) // 2
    for line_index, line in enumerate(MESSAGE):
        line_width = (len(line) * 6 - 1) * DOT
        left = (WIDTH - line_width) // 2
        y0 = top + line_index * (line_height + line_gap)
        for char_index, letter in enumerate(line):
            rows = glyphs.get(letter, glyphs[" "])
            for r in range(7):
                for c in range(5):
                    if rows[r][c] != "#":
                        continue
                    cx = left + (char_index * 6 + c) * DOT + DOT / 2 + rng.uniform(-1.5, 1.5)
                    cy = y0 + r * DOT + DOT / 2 + rng.uniform(-1.5, 1.5)
                    blob(pixels, cx, cy, DOT * rng.uniform(0.6, 0.75))
                    below_empty = r == 6 or rows[r + 1][c] != "#"
                    if below_empty and rng.random() < 0.3:
                        drip(pixels, cx, cy, rng.uniform(10, 45))


def blob(pixels, cx, cy, radius):
    for y in range(int(cy - radius), int(cy + radius) + 1):
        for x in range(int(cx - radius), int(cx + radius) + 1):
            if 0 <= x < WIDTH and 0 <= y < HEIGHT and (x - cx) ** 2 + (y - cy) ** 2 <= radius * radius:
                pixels[y][x] = INK


def drip(pixels, cx, cy, length):
    for i in range(int(length)):
        half_width = 2.0 * (1.0 - i / length) + 0.5  # thinner further down
        for x in range(int(cx - half_width), int(cx + half_width) + 1):
            y = int(cy + i)
            if 0 <= x < WIDTH and 0 <= y < HEIGHT:
                pixels[y][x] = INK


def write_png(path, pixels, rng):
    """An RGB PNG; each pixel gets a little noise so the patch looks grimy."""
    raw = bytearray()
    for row in pixels:
        raw.append(0)  # filter type 0 (none) for each row
        for (r, g, b) in row:
            n = rng.randint(-7, 7)
            raw += bytes((max(0, min(255, r + n)), max(0, min(255, g + n)), max(0, min(255, b + n))))

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))


def write_obj(folder):
    """A square facing +z with its centre at the origin: Scene1.h puts it on the back wall."""
    w, h = SIZE[0] / 2, SIZE[1] / 2
    with open(os.path.join(folder, "hidden_message.mtl"), "w", newline="\r\n") as f:
        f.write("# [OB1] R-05, the hidden message. Written by tools/make_hidden_message.py.\n")
        f.write("newmtl hidden_message\nKd 1.0 1.0 1.0\nd 1.0\nmap_Kd hidden_message.png\n")
    with open(os.path.join(folder, "hidden_message.obj"), "w", newline="\r\n") as f:
        f.write("# [OB1] R-05, the hidden message behind the picture frame (S1-03): a %.2f x %.2f m square\n" % SIZE)
        f.write("# facing +z, centred on its origin. Written by tools/make_hidden_message.py.\n")
        f.write("mtllib hidden_message.mtl\n")
        for x, y in ((-w, -h), (w, -h), (w, h), (-w, h)):
            f.write("v %.4f %.4f 0.0000\n" % (x, y))
        for u, v in ((0, 0), (1, 0), (1, 1), (0, 1)):
            f.write("vt %d %d\n" % (u, v))
        f.write("vn 0 0 1\nusemtl hidden_message\nf 1/1/1 2/2/1 3/3/1\nf 1/1/1 3/3/1 4/4/1\n")


def main():
    rng = random.Random(5)  # a fixed seed, so the file is the same every run
    os.makedirs(OUT, exist_ok=True)
    pixels = [[BACKGROUND] * WIDTH for _ in range(HEIGHT)]
    draw_message(pixels, read_glyphs(), rng)
    write_png(os.path.join(OUT, "hidden_message.png"), pixels, rng)
    write_obj(OUT)
    print("Wrote", OUT)


if __name__ == "__main__":
    main()
