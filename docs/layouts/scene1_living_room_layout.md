# Scene 1: living room layout (ART1)

![Top-down plan](scene1_living_room_plan.png)

The layout follows the living room mock-up from the theme pitch. The sizes are measured from the downloaded glTF files (AS1). Units are metres, with OpenGL axes: x to the right, y up, and z toward the front wall. The floor is at y = 0.

## Room

- Size: 6 m wide (x from -3 to 3), 5 m deep (z from -2.5 to 2.5), 2.8 m high.
- Window: on the left wall, z from 0.23 to 1.07, y from 0.95 to 2.15. The moonlight comes in here.
- Mock-up textures (Poly Haven, CC0): `old_wooden_floor_01` floor, `decrepit_wallpaper` walls, `plastered_wall_04` ceiling (SC3, R-01).
- The floor, each wall and the ceiling are separate objects (SC3), so Top hides the ceiling, Front hides the front wall and Side hides the right wall.

## Models

**x, y, z is where the model's origin goes: the translate in its model matrix (G8).** It comes from each downloaded glTF's real bounding box, so it already allows for the five models whose origin isn't at their bottom centre (see the last section). Sizes are measured from the files too. `ry` is the turn about the y axis in degrees; at 0 the model faces +z (into the room from the back wall). The models are in `assets/models/<name>/<name>_1k.gltf`.

| ID | Model | x | y | z | ry | Size w x d x h (m) | On E | Horror mode | Pivot (model coordinates) | Notes |
|---|---|---|---|---|---|---|---|---|---|---|
| S1-01 | Television_01 | -2.70 | 0.55 | 1.85 | 90 | 0.60 x 0.47 x 0.46 | Colour change | Shows static by itself |  |  |
| S1-02 | Rockingchair_01 | 1.47 | -0.10 | -0.26 | 25 | 0.71 x 0.83 x 0.99 | Rotation | Rocks slowly by itself | (0.00, 1.12, 0.18) the centre of the runners' curve (radius 1.02 m), above the seat: rock about the model's x axis and the runners stay on the floor | Pivot at the centre of its runners' curve (G8 test) |
| S1-03 | fancy_picture_frame_01 | -0.30 | 1.63 | -2.49 | 0 | 0.60 x 0.02 x 0.46 | Translation | Swings slowly | (0.00, 0.23, 0.01) top edge (the nail): swing about the model's z axis | Pivot at its top edge; hidden message behind it (R-05) |
| S1-04 | mantel_clock_01 | 0.05 | 0.52 | -1.00 | 0 | 0.34 x 0.13 x 0.16 | Scaling |  | (0.00, 0.00, 0.00) base: scale from here so it stays on the table | Scales from its base |
| S1-05 | Sofa_01 | -0.31 | 0.00 | -2.11 | 0 | 1.57 x 0.66 x 0.80 |  |  |  |  |
| S1-06 | CoffeeTable_01 | -0.30 | 0.00 | -1.00 | 0 | 1.54 x 0.97 x 0.52 |  |  |  |  |
| S1-07 | vintage_grandfather_clock_01 | 2.30 | 0.00 | -2.28 | 0 | 0.63 x 0.43 x 2.19 |  |  |  |  |
| S1-08 | wooden_bookshelf_worn | -2.68 | 0.00 | -0.60 | 90 | 1.37 x 0.58 x 2.06 |  |  |  |  |
| S1-09 | ornate_mirror_01 | 1.20 | 1.46 | -2.49 | 0 | 0.49 x 0.03 x 0.74 |  |  |  |  |
| S1-10 | Chandelier_01 | -0.30 | 2.80 | -0.61 | 0 | 0.75 x 0.82 x 0.80 |  | Sways slowly | (0.00, 0.00, 0.01) top (ceiling mount): sway about x and z | Pivot at its top (ceiling mount) |
| S1-11 | vintage_oil_lamp | -0.75 | 0.52 | -1.00 | 0 | 0.22 x 0.22 x 0.80 |  | Flickers |  | Point light |
| S1-12 | ArmChair_01 | -1.72 | 0.00 | -0.74 | 70 | 0.85 x 0.77 x 1.07 |  |  |  | Spare |
| S1-13 | GothicCabinet_01 | -2.10 | 0.00 | -2.01 | 0 | 1.72 x 1.13 x 2.36 |  |  |  | Spare |
| - | TV stand (textured box, not a model) | -2.72 | 0.00 | 1.85 | 0 | 0.50 x 0.75 x 0.55 | | | | Box like the room shell (position = its bottom centre); the TV stands on it |

The 11 models plus the 2 spares give 13; the scene needs 8 (p1). The spares can be dropped without changing the rest.

## Interactions (tuned in OB3)

| ID | Object | Animation | E distance | E angle | Stand around |
|---|---|---|---|---|---|
| S1-01 | TV | Colour change | 2.5 m | 30 degrees | about 2 m in front of the screen, facing the left wall |
| S1-02 | Rocking chair | Rotation | 2.0 m | 35 degrees | in front of the chair |
| S1-03 | Picture frame | Translation | 3.0 m | 25 degrees | on the near side of the coffee table, facing the back wall (the table and the sofa are in between, so the range is long) |
| S1-04 | Mantel clock | Scaling | 1.0 m | 30 degrees | at the near edge of the coffee table |

The test runs on the floor plane from the player's position and yaw, with objectPos = the centre of the model's bounding box (IN2).

OB3 changed two of the suggested values (2.5 m for the frame, 1.5 m for the clock). The clock stands in line with the frame, so the nearest-wins rule always picked the clock until it was out of range: now the frame works from 3.0 m and the clock only within 1.0 m, so the frame can be inspected from about 0.5 to 1 m in front of the coffee table, or from beside it. The close-up cameras and animations are in `src/game/Interactions.h`.

## Lights

- **Directional (moonlight):** blue-white (0.5, 0.6, 1.0), coming in through the window: direction about (0.83, -0.51, -0.18). With no shadows in our shader it lights the whole room, so keep it dim.
- **Point (oil lamp, S1-11):** warm (1.0, 0.75, 0.45), at about (-0.75, 1.00, -1.00), the flame. The chandelier (S1-10) can be a second point light.
- **Spot (flashlight):** held by the player, pointing where the player looks (LT4).

## Player

- Spawn: (1.8, 0, 1.7), facing the sofa and the picture frame: yaw -127 degrees in the LearnOpenGL camera's convention (front = (cos yaw, 0, sin yaw)).
- Walkable area (SC4): x from -2.7 to 2.7, z from -2.2 to 2.2. Walking through furniture is allowed unless NV5 is done.
- Eye height for the first-person camera: about 1.62 m (player model about 1.8 m tall, PL1).

## Views

- Top: looks straight down; hide the ceiling. Frame the whole 6 x 5 m room.
- Front: looks from the front wall toward the back wall (-z); hide the front wall.
- Side: looks from the right wall toward the left wall (-x); hide the right wall.

## Checks

- Every model fits inside the room and under the ceiling.
- No footprints overlap.
- Chandelier: bottom at 2.00 m, above the coffee table, so it is out of the way of the player's head.
- Nothing blocks the window.
- Changed from the mock-up: the bookshelf moved from z -0.75 to -0.60 and the armchair from z -0.85 to -0.75, so both clear the gothic cabinet, which is 1.13 m deep.

## Open points

- Done (SC1): the TV stand is a plain textured box, as in the mock-up: `assets/models/tv_stand/tv_stand.obj`, which uses the bookshelf's wood texture. It isn't on the Assets list.
- The positions are worked out, not tried in our game yet: check the room when SC1 places the models.
- The models face +z in the theme pitch mock-up renders, which used the same glTF files. Check again in our game.

## What the downloaded models showed (AS1)

- **Scale:** 11 of the 13 match Poly Haven's dimensions exactly. The mantel clock (0.34 x 0.13 m) and the grandfather clock (0.63 x 0.43 m) are smaller than their pages say in width and depth, but their heights match exactly, so the scale is right and the pages overstate the footprint. This layout uses the measured sizes.
- **Origins:** most sit at the bottom centre. Five don't, and the x, y, z column already allows for them: the rocking chair's lowest point is 0.10 m above its origin (placed at y = 0 it would float), the picture frame's and the mirror's origins are near their middles, the chandelier's is at its top (handy: it hangs and sways from there), and the gothic cabinet's is 0.11 m off its centre.
- **Separate parts (OB1, OB2):** Assimp makes one mesh per material. The TV has a single material, so its screen can't be tinted on its own: tint the whole TV. The oil lamp's flame and glass, the picture frame's canvas, the mantel clock's glass and the chandelier's bulbs are separate materials, so they can glow or change colour on their own once Draw takes a tint per mesh.
- **Textures:** every model has a colour map (diff), a normal map (nor_gl) and roughness/metal maps (arm or rough); none has a specular map (G7, LT1).
