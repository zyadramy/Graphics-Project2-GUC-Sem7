"""[ART2] Draws the Scene 2 (child's bedroom) top-down plan as docs/layouts/scene2_bedroom_plan.svg.

The numbers are the ones in docs/layouts/scene2_bedroom_layout.md: change both together.
Export the PNG with Microsoft Edge (headless), as tools/make_video_cards.ps1 does:
    python tools/make_scene2_plan.py
    msedge --headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=1 ^
        --window-size=1340,800 --screenshot=docs\\layouts\\scene2_bedroom_plan.png docs\\layouts\\scene2_bedroom_plan.svg
"""

import math
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "layouts", "scene2_bedroom_plan.svg")

S = 120.0             # pixels per metre
OX, OY = 120.0, 100.0  # where the room's back-left corner (x = -2.5, z = -2.0) goes
X0, X1, Z0, Z1 = -2.5, 2.5, -2.0, 2.0

INTERACTIVE = {"S2-01": "#9b59d0", "S2-02": "#e8833a", "S2-03": "#3a86e8", "S2-04": "#2fa35a",
               "S2-10": "#9b59d0", "S2-11": "#3a86e8"}

# id, label, x, z, ry, width, depth, kind ("model", "toy" = Sketchfab placeholder, "fallback").
# x, z is the middle of the footprint: the model's origin, except the desk lamp's (its origin is its clamp) and
# the drawer's (its drawers stand open), measured in AS2.
MODELS = [
    ("S2-05", "Bed", -1.40, -0.98, 0, 0.91, 2.00, "model"),
    ("S2-06", "Nightstand", -0.55, -1.77, 0, 0.57, 0.42, "model"),
    ("S2-04", "Desk lamp", -0.24, -1.75, 90, 0.20, 0.61, "model"),
    ("S2-07", "Drawer", 1.99, -1.00, -90, 1.72, 1.01, "model"),
    ("S2-08", "Desk", -2.21, 1.00, -90, 0.71, 0.55, "model"),
    ("S2-09", "Chair", -1.58, 1.00, -90, 0.57, 0.68, "model"),
    ("S2-10", "Alarm clock", -2.24, 1.20, 90, 0.13, 0.07, "fallback"),
    ("S2-02", "Football", 0.20, 1.00, 0, 0.22, 0.22, "model"),
    ("S2-11", "Duck", -1.40, 0.35, 0, 0.21, 0.30, "fallback"),
    ("S2-01", "Music box", 1.98, -1.40, -90, 0.20, 0.15, "toy"),
    ("S2-03", "Jack", 0.90, -0.30, 0, 0.25, 0.25, "toy"),
    ("S2-12", "Rocking horse", 1.85, 1.45, -135, 0.35, 0.90, "toy"),
    ("S2-13", "Doll", -1.40, -1.55, 0, 0.25, 0.20, "toy"),
    ("S2-14", "Teddy", 1.98, -0.55, -90, 0.30, 0.25, "toy"),
]

# E ranges: id, x, z, distance
RANGES = [("S2-01", 1.98, -1.40, 1.5), ("S2-02", 0.20, 1.00, 2.0), ("S2-03", 0.90, -0.30, 1.5), ("S2-04", -0.24, -1.75, 2.0)]
FACES_BACK = {"S2-08", "S2-04"}  # the desk's open side and the lamp's head are at their -z (ART2): arrow reversed

SPAWN = (0.90, 1.60, -132.0)  # x, z, yaw (front = (cos yaw, 0, sin yaw))
WINDOW = (0.5, 1.5)           # z range on the left wall


def P(x, z):
    return OX + (x - X0) * S, OY + (z - Z0) * S


def main():
    W, H = 1340, 800
    o = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" font-family="Segoe UI, Arial, sans-serif">' % (W, H),
         '<rect width="100%" height="100%" fill="#fff"/>',
         '<text x="70" y="30" font-size="20" font-weight="bold" fill="#222">Scene 2: child\'s bedroom, top-down plan (ART2)</text>',
         '<text x="70" y="52" font-size="12" font-style="italic" fill="#555">1 square = 0.5 m. Back wall at the top. '
         'Poly Haven sizes measured from the files (AS2); Sketchfab toys (dashed) are placeholders until AS2 picks them.</text>']
    # grid
    for i in range(int((X1 - X0) * 2) + 1):
        x = OX + i * S / 2
        o.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#eee"/>' % (x, OY, x, OY + (Z1 - Z0) * S))
    for i in range(int((Z1 - Z0) * 2) + 1):
        y = OY + i * S / 2
        o.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#eee"/>' % (OX, y, OX + (X1 - X0) * S, y))
    # E ranges
    for _id, x, z, d in RANGES:
        cx, cy = P(x, z)
        o.append('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="%s" fill-opacity="0.05" stroke="%s" stroke-dasharray="4 4" stroke-opacity="0.6"/>'
                 % (cx, cy, d * S, INTERACTIVE[_id], INTERACTIVE[_id]))
    # walkable area
    a, b = P(-2.2, -1.7)
    c, d = P(2.2, 1.7)
    o.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="none" stroke="#d04040" stroke-width="1.5" stroke-dasharray="8 5"/>' % (a, b, c - a, d - b))
    # walls
    a, b = P(X0, Z0)
    c, d = P(X1, Z1)
    o.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="none" stroke="#333" stroke-width="6"/>' % (a, b, c - a, d - b))
    w0, w1 = P(X0, WINDOW[0]), P(X0, WINDOW[1])
    o.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#8fb8ff" stroke-width="8"/>' % (w0[0], w0[1], w1[0], w1[1]))
    # moonlight arrows
    for k in range(3):
        sy = w0[1] - 30 + k * 32
        o.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#7c9cff" stroke-width="2" marker-end="url(#a)"/>' % (w0[0] - 90, sy, w0[0] - 4, sy + 12))
    o.insert(1, '<defs><marker id="a" markerWidth="8" markerHeight="8" refX="6" refY="4" orient="auto"><path d="M0,0 L8,4 L0,8 z" fill="#555"/></marker></defs>')
    o.append('<text x="%.1f" y="%.1f" font-size="12" fill="#4a6fd0">moonlight</text>' % (w0[0] - 100, w0[1] - 40))
    o.append('<text x="%.1f" y="%.1f" font-size="12" fill="#4a6fd0">window</text>' % (w0[0] - 70, w1[1] + 20))
    # wall labels
    o.append('<text x="%.1f" y="%.1f" font-size="11" fill="#555" text-anchor="middle">back wall (z = -2)</text>' % ((a + c) / 2, b - 12))
    o.append('<text x="%.1f" y="%.1f" font-size="11" fill="#555" text-anchor="middle">front wall (z = +2): hidden in Front view</text>' % ((a + c) / 2, d + 22))
    o.append('<text x="%.1f" y="%.1f" font-size="11" fill="#555" transform="rotate(-90 %.1f %.1f)" text-anchor="middle">left wall (x = -2.5)</text>' % (a - 14, (b + d) / 2, a - 14, (b + d) / 2))
    o.append('<text x="%.1f" y="%.1f" font-size="11" fill="#555" transform="rotate(90 %.1f %.1f)" text-anchor="middle">right wall (x = +2.5): hidden in Side view</text>' % (c + 16, (b + d) / 2, c + 16, (b + d) / 2))
    # spawn + flashlight
    sx, sy = P(SPAWN[0], SPAWN[1])
    yaw = math.radians(SPAWN[2])
    tip = lambda ang: (sx + 120 * math.cos(yaw + ang), sy + 120 * math.sin(yaw + ang))
    p1, p2 = tip(math.radians(-17)), tip(math.radians(17))
    o.append('<polygon points="%.1f,%.1f %.1f,%.1f %.1f,%.1f" fill="#fff3a0" fill-opacity="0.8" stroke="#e6c800"/>' % (sx, sy, p1[0], p1[1], p2[0], p2[1]))
    o.append('<circle cx="%.1f" cy="%.1f" r="10" fill="#1d2f50"/>' % (sx, sy))
    o.append('<text x="%.1f" y="%.1f" font-size="12" font-weight="bold" fill="#222">spawn</text>' % (sx + 14, sy + 20))
    # models (big ones first, so the small ones on top stay visible)
    for mid, label, x, z, ry, w, dep, kind in sorted(MODELS, key=lambda m: -m[5] * m[6]):
        cx, cy = P(x, z)
        fill = INTERACTIVE.get(mid, "#d8cfc4")
        dash = ' stroke-dasharray="5 3"' if kind == "toy" else ""
        op = "0.85" if mid in INTERACTIVE else "0.9"
        o.append('<g transform="translate(%.1f %.1f) rotate(%.1f)">' % (cx, cy, -ry))
        o.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s" fill-opacity="%s" stroke="#555"%s/>'
                 % (-w * S / 2, -dep * S / 2, w * S, dep * S, fill, op, dash))
        if w * dep > 0.1:
            sign = -1 if mid in FACES_BACK else 1
            o.append('<line x1="0" y1="0" x2="0" y2="%.1f" stroke="#333" stroke-width="1.5" marker-end="url(#a)"/>' % (sign * (dep * S / 2 - 4)))
        o.append('</g>')
        ty = cy - max(w, dep) * S / 2 - 4 if w * dep < 0.1 else cy - 6
        if mid in ("S2-04", "S2-10"):  # on top of another model: label below it
            ty = cy + max(w, dep) * S / 2 + 14
        o.append('<text x="%.1f" y="%.1f" font-size="11" fill="#222" text-anchor="middle">%s</text>' % (cx, ty, mid))
    # football path
    a, b = P(0.20, 1.0)
    c, d = P(1.20, 1.0)
    o.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#e8833a" stroke-width="2" stroke-dasharray="6 4" marker-end="url(#a)"/>' % (a + 14, b, c, d))
    o.append('<text x="%.1f" y="%.1f" font-size="10" fill="#b0601e">rolls 1 m and back</text>' % (a + 20, b + 18))
    # lamp light
    lx, ly = P(-0.43, -1.77)
    o.append('<circle cx="%.1f" cy="%.1f" r="9" fill="#ffd23f" stroke="#c9a000"/>' % (lx, ly))
    o.append('<circle cx="%.1f" cy="%.1f" r="70" fill="#ffd23f" fill-opacity="0.12"/>' % (lx, ly))
    # view cameras
    a, b = P(0, Z1)
    o.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#333" stroke-width="1.5" marker-end="url(#a)"/>' % (a, b + 70, a, b + 38))
    o.append('<text x="%.1f" y="%.1f" font-size="10" fill="#333">Front view camera</text>' % (a + 8, b + 66))
    a, b = P(X1, 0)
    o.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#333" stroke-width="1.5" marker-end="url(#a)"/>' % (a + 70, b, a + 38, b))
    o.append('<text x="%.1f" y="%.1f" font-size="10" fill="#333">Side view</text>' % (a + 42, b + 16))
    o.append('<text x="%.1f" y="%.1f" font-size="10" fill="#333">camera</text>' % (a + 42, b + 28))

    # legend
    lx, y = 900, 100
    def line(t, bold=False, size=12, dy=19):
        nonlocal y
        o.append('<text x="%d" y="%d" font-size="%d"%s fill="#222">%s</text>' % (lx, y, size, ' font-weight="bold"' if bold else "", t))
        y += dy
    def swatch(color, t, dash=False):
        nonlocal y
        o.append('<rect x="%d" y="%d" width="14" height="14" fill="%s" stroke="#555"%s/>' % (lx, y - 11, color, ' stroke-dasharray="3 2"' if dash else ""))
        o.append('<text x="%d" y="%d" font-size="12" fill="#222">%s</text>' % (lx + 22, y, t))
        y += 22
    line("Interactive (E)", True, 13, 24)
    swatch(INTERACTIVE["S2-01"], "<tspan font-weight='bold'>S2-01</tspan> Music box: rotation (or S2-10 alarm clock)", True)
    swatch(INTERACTIVE["S2-02"], "<tspan font-weight='bold'>S2-02</tspan> Football: translation")
    swatch(INTERACTIVE["S2-03"], "<tspan font-weight='bold'>S2-03</tspan> Jack-in-the-box: scaling (or S2-11 duck)", True)
    swatch(INTERACTIVE["S2-04"], "<tspan font-weight='bold'>S2-04</tspan> Desk lamp: colour change")
    y += 6
    line("Other models", True, 13, 22)
    for t in ["S2-05 Old bed frame", "S2-06 Nightstand", "S2-07 Vintage wooden drawer", "S2-08 School desk",
              "S2-09 School chair", "S2-10 Alarm clock (on the desk)", "S2-11 Rubber duck (floor)",
              "S2-12 Rocking horse (toy)", "S2-13 Creepy doll (on the bed, toy)", "S2-14 Teddy bear (on the drawer, toy)"]:
        line("<tspan font-weight='bold'>%s</tspan>%s" % (t[:5], t[5:]))
    y += 6
    line("Lights", True, 13, 22)
    line("Directional: moonlight, through the window")
    line("Point: the desk lamp on the nightstand (S2-04)")
    line("Spot: the player's flashlight")
    y += 6
    line("Marks", True, 13, 22)
    line("dashed red: walkable area (0.3 m from the walls)")
    line("dotted circles: suggested E distance (OB4)")
    line("arrows: the way each model faces")
    line("dashed outline: Sketchfab toy, placeholder size")
    o.append("</svg>")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(o))
    print("wrote", os.path.normpath(OUT))


if __name__ == "__main__":
    main()
