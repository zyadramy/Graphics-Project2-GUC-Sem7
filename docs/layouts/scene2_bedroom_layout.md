# Scene 2: child's bedroom layout (ART2)

![Top-down plan](scene2_bedroom_plan.png)

The plan is drawn by `tools/make_scene2_plan.py` (see the steps at the top of that file to export the PNG). Units are metres, with the same OpenGL axes as Scene 1: x to the right, y up, z toward the front wall. The floor is at y = 0.

The Poly Haven sizes come from Poly Haven's API (`api.polyhaven.com/info/<name>`, checked on Dec 6). None of the Scene 2 models are downloaded yet (AS2), so **the origins aren't measured**: the table assumes each model's origin is at its bottom centre, as most of Scene 1's were. When AS2 downloads them, check each one as ART1's last section did and correct x, y, z here.

## Room

- Size: 5 m wide (x from -2.5 to 2.5), 4 m deep (z from -2 to 2), 2.8 m high, the same height as the living room.
  - A child's room is smaller than the living room (6 x 5 m). It still fits the 2 m bed and the nightstand along the back wall, the 1.72 m drawer along the right wall, the desk under the window, and about 1 m of clear floor in the middle for the football to roll.
- Window: on the left wall, z from 0.5 to 1.5, y from 1.0 to 2.1. The moonlight comes in here. The desk stands under it (0.88 m high, so it doesn't block it).
- Textures (Poly Haven, CC0; Assets R-06 to R-09): `old_wood_floor` floor, `peeling_painted_wall` walls, `worn_cracked_plaster` ceiling, `white_planks_clean` window frame.
- The floor, each wall, the ceiling and the window panel are separate objects (SC3, `src/game/RoomShell.h`): Top hides the ceiling, Front the front wall and Side the right wall.

## Models

**x, y, z is where the model's origin goes** (the translate in its model matrix, G8). `ry` is the turn about y in degrees; at 0 the model faces +z (into the room from the back wall), at 90 it faces +x and at -90 it faces -x. Sizes are w x d x h: width along the model's x, depth along its z and height, before `ry`. The Sketchfab toys aren't picked yet: their sizes are placeholders, marked *.

| ID | Model | x | y | z | ry | Size w x d x h (m) | On E | Horror mode | Pivot (model coordinates) | Notes |
|---|---|---|---|---|---|---|---|---|---|---|
| S2-01 | Music box (Sketchfab) | 1.98 | 1.09 | -1.40 | -90 | 0.20 x 0.15 x 0.15 * | Rotation: spins while it plays | Spins slowly by itself | base centre; spin about y | On the drawer top. If none is picked, S2-10 spins instead |
| S2-02 | football | 0.20 | 0.11 | 1.00 | 0 | 0.22 ball (API: 0.51 x 0.22 x 0.22) | Translation: rolls 1 m toward +x and back | | ball centre; roll about z | On the floor. y = its radius if the origin is at the centre. **The API's 0.51 m width is too big for one football: check the file in AS2** (two balls, or a wrong scale) |
| S2-03 | Jack-in-the-box (Sketchfab) | 0.90 | 0.00 | -0.30 | 0 | 0.25 x 0.25 x 0.30 * | Scaling: springs up and grows | Bobs up and down | base centre; grow upward | On the floor. If none is picked, S2-11 grows instead |
| S2-04 | desk_lamp_arm_01 | -0.55 | 0.70 | -1.80 | 0 | 0.62 x 0.41 x 0.88 | Colour change: flickers and shifts colour | Flickers | | On the nightstand; the room's point light (starts on). 2.5 cm wider than the nightstand on each side: turn it a little if that shows |
| S2-05 | old_bed_frame | -1.40 | 0.00 | -0.98 | 0 | 0.90 x 2.00 x 1.20 | | | | Headboard against the back wall |
| S2-06 | ClassicNightstand_01 | -0.55 | 0.00 | -1.77 | 0 | 0.57 x 0.42 x 0.70 | | | | Right of the bed, against the back wall |
| S2-07 | vintage_wooden_drawer_01 | 1.98 | 0.00 | -1.00 | -90 | 1.72 x 1.01 x 1.09 | | | | Against the right wall, facing into the room |
| S2-08 | SchoolDesk_01 | -2.20 | 0.00 | 1.00 | 90 | 0.71 x 0.55 x 0.88 | | | | Against the left wall, under the window |
| S2-09 | SchoolChair_01 | -1.58 | 0.00 | 1.00 | -90 | 0.57 x 0.68 x 1.01 | | | | Facing the desk |
| S2-10 | alarm_clock_01 | -2.25 | 0.75 | 1.20 | 90 | 0.23 x 0.17 x 0.17 | (Rotation, if it replaces the music box) | (Spins slowly) | base centre; spin about y | On the desk. y = the desk top: 0.75 is a guess, measure it in AS2 |
| S2-11 | rubber_duck_toy | -1.40 | 0.00 | 0.35 | 0 | 0.21 x 0.30 x 0.29 | (Scaling, if it replaces the jack-in-the-box) | | base centre; grow upward | On the floor at the foot of the bed |
| S2-12 | Rocking horse (Sketchfab) | 1.85 | 0.00 | 1.45 | -135 | 0.35 x 0.90 x 0.70 * | | Rocks by itself | under the runners; rock about its x axis | Front-right corner, facing into the room. Measure its runners' curve like the rocking chair's (S1-02) |
| S2-13 | Creepy doll (Sketchfab) | -1.40 | 0.50 | -1.55 | 0 | 0.25 x 0.20 x 0.45 * | | Slowly turns to face the player | base centre; turn about y | Sitting on the bed's pillow end. y = the mattress top: measure it in AS2 |
| S2-14 | Teddy bear (Sketchfab) | 1.98 | 1.09 | -0.55 | -90 | 0.30 x 0.25 x 0.35 * | | | | On the drawer top |

With only the Poly Haven models (S2-02, S2-04 to S2-11) the room has 9 different textured models and 4 interactive ones (S2-10 rotation, S2-02 translation, S2-11 scaling, S2-04 colour change), so it meets p1-2 even if no Sketchfab toy is picked. None of these models is in Scene 1 (p2).

## Interactions (suggested values, tuned in OB4)

| ID | Object | Animation | E distance | E angle | Stand around |
|---|---|---|---|---|---|
| S2-01 (or S2-10) | Music box on the drawer (or alarm clock on the desk) | Rotation | 1.5 m | 30 degrees | in front of the drawer, facing the right wall (or next to the chair, facing the desk) |
| S2-02 | Football | Translation | 2.0 m | 35 degrees | about 1.5 m from the ball; the camera turns to follow it as it rolls (Changes v5, 1) |
| S2-03 (or S2-11) | Jack-in-the-box (or rubber duck) | Scaling | 1.5 m | 30 degrees | in front of it |
| S2-04 | Desk lamp | Colour change | 2.0 m | 30 degrees | between the bed and the drawer, facing the back wall |

The test runs on the floor plane from the player's position and yaw, with objectPos = the centre of the model's bounding box (IN2), as in Scene 1.

## Lights

- **Directional (moonlight):** blue-white (0.5, 0.6, 1.0), intensity about 0.55, coming in through the window on the left wall: direction about (0.83, -0.51, -0.18), the same as the living room's, since both windows are on the left wall. Keep it dim: with no shadows it lights the whole room.
- **Point (desk lamp, S2-04):** warm (1.0, 0.85, 0.6), at the bulb, about (-0.45, 1.35, -1.70): measure the bulb's position when the lamp is downloaded (AS2). It starts on (Assets S2-04). The second point-light slot is free.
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
- No footprints overlap: the bed (x -1.85 to -0.95) and the nightstand (x -0.84 to -0.27) are 11 cm apart; the chair's back edge stops at the desk's edge (x -1.92).
- The football's path (x 0.09 to 1.31, z 0.89 to 1.11) is clear of the rocking horse, the jack-in-the-box and the spawn point.
- Nothing blocks the window: the desk (0.88 m) and the alarm clock (0.92 m at its top) are below its bottom edge (1.0 m).
- Small objects on furniture (lamp, alarm clock, music box, teddy, doll) need the furniture's real top height from the downloaded file.

## Open points (AS2, SC2)

- Measure every origin and every top height (desk, mattress, drawer, nightstand) after downloading, and fix this table.
- Check the football's size (see its row).
- Pick the Sketchfab toys and replace the placeholder sizes; write down each author for the credits.
- The room shell for this room is ready (`assets/models/RoomShell_Bedroom/`, SC3): `loadScene2` calls `addBedroomShell` from `src/game/RoomShell.h`.
