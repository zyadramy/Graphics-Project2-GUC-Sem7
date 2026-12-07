# Scene 2: child's bedroom layout (ART2)

![Top-down plan](scene2_bedroom_plan.png)

The plan is drawn by `tools/make_scene2_plan.py` (see the steps at the top of that file to export the PNG). Units are metres, with the same OpenGL axes as Scene 1: x to the right, y up, z toward the front wall. The floor is at y = 0.

The Poly Haven models were downloaded and measured on Dec 7 (AS2): the sizes, origins and top heights below are from the files, and `src/game/Scene2.h` uses the same numbers. Their origins are at their bottom centres, except the football's and the desk lamp's (see their rows). The 5 Sketchfab toys (CC BY 4.0, credited in `assets/README.md`) were downloaded and measured on Dec 7 too.

## Room

- Size: 5 m wide (x from -2.5 to 2.5), 4 m deep (z from -2 to 2), 2.8 m high, the same height as the living room.
  - A child's room is smaller than the living room (6 x 5 m). It still fits the 2 m bed and the nightstand along the back wall, the 1.72 m drawer along the right wall, the desk under the window, and about 1 m of clear floor in the middle for the football to roll.
- Window: on the left wall, z from 0.5 to 1.5, y from 1.0 to 2.1. The moonlight comes in here. The desk stands under it (0.88 m high, so it doesn't block it).
- Textures (Poly Haven, CC0; Assets R-06 to R-09): `old_wood_floor` floor, `peeling_painted_wall` walls, `worn_cracked_plaster` ceiling, `white_planks_clean` window frame.
- The floor, each wall, the ceiling and the window panel are separate objects (SC3, `src/game/RoomShell.h`): Top hides the ceiling, Front the front wall and Side the right wall.

## Models

**x, y, z is where the model's origin goes** (the translate in its model matrix, G8). `ry` is the turn about y in degrees; at 0 the model faces +z (into the room from the back wall), at 90 it faces +x and at -90 it faces -x. Sizes are w x d x h: width along the model's x, depth along its z and height, before `ry`. The Sketchfab toys come in their own units and turned their own way: each has a scale in `Scene2.h`, their sizes are after it, and their x, y, z isn't where they stand (each row's Notes say where).

| ID | Model | x | y | z | ry | Size w x d x h (m) | On E | Horror mode | Pivot (model coordinates) | Notes |
|---|---|---|---|---|---|---|---|---|---|---|
| S2-01 | Music box (Sketchfab) | 1.665 | 1.08 | -1.264 | -50.9 | 0.28 x 0.13 x 0.08 | Rotation: spins while it plays | Turns slowly by itself | its footprint's centre, (0.116, 0, -0.4126); spin about y | Scale 0.8. On the drawer top, centred at (1.98, 1.08, -1.40), its long side to the room: the file has it turned 39 degrees, 0.43 m from its origin |
| S2-02 | football | 0.05 | 0.00 | 1.00 | 0 | 0.22 ball | Translation: rolls 1 m toward +x and back | | ball centre, (0.15, 0.111, 0); roll about z | On the floor: the ball's centre lands at (0.20, 0.11, 1.00). Poly Haven's file has two balls side by side, deflated and inflated (hence the API's 0.51 m): `football_1k.gltf`'s scene keeps only the inflated one (`assets/README.md`) |
| S2-03 | Jack-in-the-box (Sketchfab) | 0.595 | 0.00 | -0.30 | -90 | 0.16 x 0.24 x 0.35 | Scaling: springs up and grows | Bobs up and down | base centre, (0, 0, -0.0339); grow upward | Scale 9 (3.9 cm tall in the file). On the floor, centred at (0.90, 0, -0.30); it faces +x in the file, so -90 turns it to the front |
| S2-04 | desk_lamp_arm_01 | -0.25 | 0.70 | -1.77 | 90 | 0.20 x 0.61 x 0.89 | Colour change: flickers and shifts colour | Flickers | | A clamp-on arm lamp: its origin is its clamp. Clamped to the nightstand's right edge, its head over the nightstand leans toward the bed; its elbow reaches 32 cm past the nightstand's right side, 1.08 m up. Its bulb glows in the file (LT5) and is the room's point light (starts on) |
| S2-05 | old_bed_frame | -1.40 | 0.00 | -0.98 | 0 | 0.91 x 2.00 x 1.20 | | | | Headboard (1.20 m, at its -z end) against the back wall; mattress top 0.50 m |
| S2-06 | ClassicNightstand_01 | -0.55 | 0.00 | -1.77 | 0 | 0.57 x 0.42 x 0.70 | | | | Right of the bed, against the back wall, its open shelf facing the room; top 0.70 m |
| S2-07 | vintage_wooden_drawer_01 | 2.05 | 0.00 | -1.00 | -90 | 1.72 x 1.01 x 1.09 | | | | Against the right wall (its back 1 cm from it), facing into the room; top 1.08 m. Its drawers stand a little open, up to 12 cm |
| S2-08 | SchoolDesk_01 | -2.21 | 0.00 | 1.00 | -90 | 0.71 x 0.55 x 0.88 | | | | Against the left wall, under the window. Its book box opens at its back (-z), so -90 turns the opening toward the chair; top 0.88 m |
| S2-09 | SchoolChair_01 | -1.58 | 0.00 | 1.00 | -90 | 0.57 x 0.68 x 1.01 | | (Tips back on its rear legs, if it replaces the rocking horse) | under the rear legs, (0, 0, -0.327); tip about x | Facing the desk; seat 0.50 m |
| S2-10 | alarm_clock_01 | -2.25 | 0.883 | 1.20 | 90 | 0.13 x 0.07 x 0.17 | (Rotation, if it replaces the music box) | (Spins slowly) | base centre; spin about y | On the desk top, facing the room. Its glass face is drawn after the opaque meshes (G7) |
| S2-11 | rubber_duck_toy | -1.40 | 0.00 | 0.35 | 0 | 0.21 x 0.30 x 0.29 | (Scaling, if it replaces the jack-in-the-box) | (Turns to face the player, if it replaces the doll) | base centre; grow upward; turn about y | On the floor at the foot of the bed |
| S2-12 | Rocking horse (Sketchfab) | 1.911 | 0.169 | 1.289 | 135 | 0.97 x 0.44 x 0.56 | | Rocks 10 degrees each way | the centre of its runners' arc, (37, 1003, -195.8); rock about its z axis | Scale 0.0008 (the file is in mm). Front-right corner, centred at (1.80, 0, 1.40), facing the back-left: it faces +x in the file. Its runners are an arc of radius 1.22 m in the file (0.97 m here), so it rocks on them like the rocking chair (S1-02) |
| S2-13 | Creepy doll (Sketchfab) | -1.40 | 0.504 | -1.467 | 0 | 0.40 x 0.29 x 0.50 | | Slowly turns to face the player | its feet, (0, 0, -1.0035); turn about y | Scale 0.0824. Standing on the bed's springs (0.50 m) at its head end, its feet at (-1.40, 0.50, -1.55). Its hair and veil are a cut-out texture (`model.frag`, AS2) |
| S2-14 | Teddy bear (Sketchfab) | 1.967 | 1.083 | -0.548 | -90 | 0.35 x 0.25 x 0.18 | | | | Scale 0.0174. Lying on its back on the drawer top, centred at (1.98, 1.08, -0.55), its head toward the back wall |

The room has 14 different textured models and 4 interactive ones (S2-01 rotation, S2-02 translation, S2-03 scaling, S2-04 colour change). With only the Poly Haven models (S2-02, S2-04 to S2-11) it would still have 9 and 4 (S2-10 and S2-11 standing in), so it meets p1-2 either way. None of these models is in Scene 1 (p2).

## Interactions (suggested values, tuned in OB4)

| ID | Object | Animation | E distance | E angle | Stand around |
|---|---|---|---|---|---|
| S2-01 (or S2-10) | Music box on the drawer (or alarm clock on the desk) | Rotation | 1.5 m | 30 degrees | in front of the drawer, facing the right wall (or next to the chair, facing the desk) |
| S2-02 | Football | Translation | 2.0 m | 35 degrees | about 1.5 m from the ball; the camera turns to follow it as it rolls (Changes v5, 1) |
| S2-03 (or S2-11) | Jack-in-the-box (or rubber duck) | Scaling | 1.5 m | 30 degrees | in front of it (the duck's close-up camera stands at its front right, clear of the chair) |
| S2-04 | Desk lamp | Colour change | 2.0 m | 30 degrees | between the bed and the drawer, facing the back wall |

The test runs on the floor plane from the player's position and yaw, with objectPos = the centre of the model's bounding box (IN2), as in Scene 1.

## Lights

- **Directional (moonlight):** blue-white (0.5, 0.6, 1.0), intensity about 0.55, coming in through the window on the left wall: direction about (0.83, -0.51, -0.18), the same as the living room's, since both windows are on the left wall. Keep it dim: with no shadows it lights the whole room.
- **Point (desk lamp, S2-04):** warm (1.0, 0.85, 0.6), at the bulb, (-0.43, 1.40, -1.77), measured from the file (AS2). It starts on (Assets S2-04). The second point-light slot is free.
- **Spot (flashlight):** held by the player, pointing where the player looks (LT4).
- The L key's looks (LT6) and keys 7, 8 and 9 (LT5) apply to this room's lights too.

## Player

- Spawn: (0.90, 0, 1.60), near the front wall, facing the bed: yaw -132 degrees in the LearnOpenGL camera's convention (front = (cos yaw, 0, sin yaw)).
- Walkable area (SC4): x from -2.2 to 2.2, z from -1.7 to 1.7.
- Eye height: about 1.62 m, as in Scene 1.

## Views

- Top: looks straight down; hide the ceiling. Frame the whole 5 x 4 m room.
- Front: looks from the front wall toward the back wall (-z); hide the front wall.
- Side: looks from the right wall toward the left wall (-x); hide the right wall.

## Checks

- Every model fits inside the room and under the ceiling (the tallest, the bed, is 1.20 m).
- No footprints overlap: the bed (x -1.85 to -0.94) and the nightstand (x -0.83 to -0.27) are 11 cm apart; the chair's front edge stops 1.4 cm short of the desk's edge (x -1.93).
- The football's path (x 0.09 to 1.31, z 0.89 to 1.11) is clear of every other model and of the spawn point.
- The window: the desk (0.88 m) is below its bottom edge (1.0 m). The alarm clock on it reaches 1.06 m, 25 cm in front of the wall, so its top shows against the window frame's bottom edge.
- Small objects stand on the measured tops: the lamp on the nightstand (0.70 m), the alarm clock on the desk (0.88 m), the music box and the teddy on the drawer (1.08 m), the doll on the bed's springs (0.50 m).
- The rocking horse, turned 45 degrees, has its nearest corner at (1.30, 1.21): 9 cm clear of the football's path and 0.4 m from the spawn point. Rocking, its lowest point stays on the floor.

## Open points (AS2, SC2)

- The 5 Sketchfab toys are in (Dec 7): the first choice for each, from the list of CC BY candidates, credited in `assets/README.md`. The alarm clock (S2-10) and the rubber duck (S2-11) stay as props: their interactions and horror motions step aside because the toys are in (`standInFor`).
- The Assets tab of `docs/GUC_Project2_Requirements_Sheet_v5.xlsx` still lists S2-01, S2-03 and S2-12 to S2-14 as ideas: put in their links, authors and licences (AS3).
- The room shell for this room is ready (`assets/models/RoomShell_Bedroom/`, SC3): `loadScene2` calls `addBedroomShell` from `src/game/RoomShell.h`.
