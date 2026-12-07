# Graphics-Project2-GUC-Sem7

DMET502 Computer Graphics, Winter 2026. Project 2: 3D World Navigation with a horror effect.

- **Theme:** an abandoned house. Scene 1 is the living room, Scene 2 the child's bedroom.
- **Deadline:** Sat Dec 12, 2026, 11:59 PM.
- **Plan, owners and status:** `docs/GUC_Project2_Requirements_Sheet_v5.xlsx`.
- **Spec:** `docs/DMET502 - Project 2 Description.pdf`.

Keep this repo private.

## What's here

| Path | What it is |
|---|---|
| `CMakeLists.txt` | Project 1's CMake file (the course starter plus miniaudio), with Assimp added (G6). |
| `src/main.cpp` | The game's entry point: the window, an OpenGL 3.3 core context and the render loop with depth testing (G1). It draws the room shown now and the player model, which walks and turns with the keys (W/S/A/D, arrow keys), seen from the third- or first-person camera, with the HUD on top (G10). Keys 1 and 2 switch to Scene 1 (the living room) and Scene 2 (the bedroom) at any time (NV4). Keys 7, 8 and 9 turn the moonlight, the lamps and the phone flashlight on and off (LT5); L cycles the lights' looks (LT6). H toggles horror mode. E inspects the object the player is near and facing (IN1-IN4). T, F and G switch to the Top, Front and Side views and back; P is Perspective: it switches first and third person, or leaves Top, Front or Side (VW1, VW5). Esc quits. |
| `src/shaders/` | Our vertex and fragment shaders for the models (G1) and for the HUD (`hud.vert`, `hud.frag`, G10). `model.frag` lights them with Blinn-Phong (LT1): ambient + diffuse + specular from at most 1 directional, 2 point and 1 spot light, with distance falloff for the point lights and a soft-edged cone for the spot (LT2-LT4), one specular strength for every model, and a glow colour for glowing parts. A cut-out texture's pixels with alpha under 0.5 are thrown away (the doll's hair and veil, AS2). In horror mode it adds a dark red fog that thickens with the distance from the camera and a vignette that darkens the window's edges, both easing in and out with horror mode (HR5). The HUD's shader has neither. |
| `src/model/` | The Lab 4 template's `camera.h`, `mesh.h`, `model.h`, `shader.h` and `stb_image.h`, plus `stb_image.cpp` (G7). |
| `src/engine/SceneObject.h`, `src/engine/Scene.h` | The shared structs (G5). A `SceneObject` is a placed model: its starting position, rotation, scale, tint and pivot, plus separate interaction and horror layers that can each be cleared. Its glow (LT1) is added on top of the lighting. `modelMatrix()` applies the layers' movement, and their rotation and scale about the pivot (G8). A `Scene` is a room: its objects, lights, spawn point, walkable area and room box. An object marked `solid` (large furniture) gets a floor box: `findFloorBoxes()` finds the (x, z) box around its model's vertices once at load, where it stands at rest (NV5). A `Light`'s colour is `finalColor(on)`: its base colour x intensity x on/off x its interaction and horror layers. |
| `src/engine/Lighting.h` | Sends a room's lights, the phone flashlight and the camera position to `model.frag` once per frame (`uploadLights`, LT1). `matchGlowsToLights` makes the oil lamp's flame and the window pane go out with their light (7, 8) and turn red and flicker with it in horror mode (`Light::glowObject`, LT5). `makeFlashlight` and `aimFlashlight` make the flashlight and point it from the phone along the player's yaw and pitch, never the camera's (LT4). `cameraPosition(view)` gives the Top, Front and Side cameras' position for the highlights. `handleLightKeys` is keys 7, 8 and 9 (LT5). `uploadAtmosphere` sends horror mode's fog and vignette, scaled by `Horror::strength()`, once per frame (HR5); Top, Front and Side get the vignette but no fog, because their cameras stand outside the room. |
| `src/game/RoomShell.h` | The room shells (SC3): `addLivingRoomShell` and `addBedroomShell` add each room's floor, four walls, ceiling and window panel as separate objects, ids R-01 to R-09. `hideShellInViews` tells the views which pieces to hide: the ceiling in Top, the front wall in Front, the right wall in Side. |
| `src/game/Scene2.h` | Scene 2's room box, walkable area, spawn point, shell and lights, and its 14 models, from the layout in `docs/layouts/` (SC2, ART2): the moonlight and the desk lamp (S2-04), the room's point light. The models are D's (AS2): all 14 are in, placed from their measured sizes; the 5 Sketchfab toys also have a scale, since they come in their own units. A line whose folder isn't in `assets/models/` is skipped quietly. The bed, the nightstand, the drawer, the desk, the chair and the rocking horse are `solid` (NV5). |
| `src/game/SceneSwitch.h` | Scene switching (NV4). Keys 1 and 2 open the living room and the bedroom at any time, in any view and camera mode. Both rooms are loaded at startup, so it's instant. A switch ends a running interaction, leaves the old room with clean horror and interaction layers, and puts the player on the new room's spawn point. Horror mode, the view, first or third person, keys 7, 8 and 9 and the L look stay as they are (T7, LT5). The room's name shows on the HUD for 2 s. |
| `src/game/Scene1.h` | Scene 1's models and lights, from the layout in `docs/layouts/` (SC1): the moonlight, the oil lamp and the chandelier (LT2, LT3), and R-05, the hidden message on the wall behind the picture frame (OB1). It marks the eight large pieces of furniture `solid`, so the player can't walk through them (NV5). |
| `src/game/PlayerModel.h` | The player model (PL1), loaded once for both rooms. `draw(shader, position, yaw)` stands it on the floor at the player's position, 1.8 m tall, facing the yaw, with its own model matrix. `phonePosition(position, yaw)` is where the flashlight starts (LT4). |
| `src/game/Horror.h` | Horror mode (HR1-HR4). H turns it on and off; the TV flickers, the rocking chair rocks, the picture frame swings and the chandelier sways; in the bedroom the music box turns, the jack-in-the-box bobs, the rocking horse rocks and the doll turns to face the player (`horrorMotions()`, HR4). If one of those toys is missing, the alarm clock turns, the rubber duck turns to face the player or the school chair tips back on its rear legs in its place. The camera shakes a little, in every view (`shake()`, HR2). The moonlight and the lamps turn red, the lamps flicker, the chandelier's light sways with it and the phone flashlight fails now and then (`updateLights()`, HR3). It eases in and out and only writes the objects' and lights' horror layers, so turning it off restores everything exactly. `pause(id, true)` stills one object while its interaction runs (T10), and `leave()` clears a room's horror layers before a scene switch (NV4). `strength()` also eases the fog and vignette in and out (HR5). |
| `src/game/Interactions.h` | The interaction system (IN1-IN4) and both rooms' four interactive objects (OB1-OB3). `interactables()` lists each object's E distance and viewing angle, its close-up camera and its animation. In the bedroom the music box spins, the football rolls with the camera following it, the jack-in-the-box springs up and the desk lamp and its light change colour; the alarm clock and the rubber duck stand in for the music box and the jack-in-the-box if those aren't in (ART2). E works only within both, measured on the floor from the player's feet and yaw to the object's centre; the nearest wins, in every view. The keys lock, the object's horror motion pauses (T10), the camera moves in (CM3), the animation plays on the object's interaction layer, then the layer is cleared and the camera moves back to the view it came from. A second E ends it early; T, F, G or P end it first (T11), and so does a scene switch (`stop()`, NV4). The TV changes colour, the rocking chair rocks, the picture frame slides aside to show the message and the mantel clock grows with each chime. On the HUD: "PRESS E TO INSPECT ..." (IN5) and "INSPECTED 1/8" (IN6). |
| `src/game/LightEffects.h` | Light animation (LT6). L cycles the room lights through Normal, Moonlit, Ember, Pulse and Colour cycle (the last two animate on their own, from the time). It sets each light's base colour and intensity from values saved per room, so Normal is exact and the horror and interaction layers and keys 7, 8 and 9 still work on top. The look is shared by both rooms. Its name shows on the HUD for 2 s. The flashlight keeps its white light. |
| `src/game/Views.h` | The four views (VW1-VW4). T, F and G switch to Top, Front and Side, and the same key again goes back to normal navigation. P calls `togglePerspective()`, which `main.cpp` sets to the cameras' first/third-person switch (CM2), or leaves Top, Front or Side. Top, Front and Side are orthographic cameras that frame the current Scene's `roomMin`/`roomMax` above the buttons at the window's aspect, so they re-frame after a resize or a scene switch. The player model always shows in them. `hideInTop`, `hideInFront` and `hideInSide` list the objects each view hides by id: empty until the room shells exist (SC3). |
| `src/game/Player.h` | The player's position, yaw and pitch, moved by `update(window, dt, scene)` every frame (NV1-NV3, SC4): W/S walk and A/D step along the floor at 1.6 m/s (diagonals aren't faster), the arrow keys turn at 90 degrees/s with the pitch held within 89 degrees, and the position is clamped to the room's walkable area. The player can't walk through the large furniture: each step moves along x, then z, and stops at a floor box grown by the player's 0.25 m radius, so they slide along the furniture instead of stopping (NV5). `FrameClock` gives each frame's time from `glfwGetTime()` (G9). |
| `src/game/Cameras.h` | The player's cameras (CM1-CM3). `PlayerCameras` gives the first-person camera at the eyes (1.62 m) and the third-person camera over the right shoulder, which stops before the room's walls; `togglePerspective()` switches them with a short blend (`Views` calls it for P and the Perspective button, VW5), and `showPlayerModel()` hides the model only in first person (PL2). `CameraMove` blends a camera's position and look direction over time, turning the short way round, for the interaction camera (IN3, IN4) and the views. |
| `src/engine/Font.h` | Project 1's bitmap font, for the button labels and hints (G10). |
| `src/engine/Picking.h` | Project 1's `pointInRect`, used by `Button.h`. |
| `src/ui/Button.h` | Project 1's on-screen button. The four view buttons use it for their rectangles, labels and clicks (VW1). |
| `src/ui/Hud.h` | The HUD layer (G10): rectangles and `Font.h` text in pixels from the window's top-left corner, drawn after the 3D scene in one draw call, with its own shader, an orthographic projection and no depth test. For the view buttons, the "Press E" hint (IN5) and the objects counter (IN6). |
| `src/ui/ViewButtons.h` | The four view buttons at the bottom of the window (VW1): Top, Front, Side and Perspective, each with its key; the active one is lit. Sized from the window, so the text stays readable: one row, or two in a narrow window. |
| `src/audio/`, `src/game/SoundEvents.h`, `src/game/GameSounds.h` | The sound system (AU1, AU2): miniaudio plays sounds that `Synth.h` builds in code at start-up, so there are no sound files. The background music is a slow low drone with wind and an out-of-tune music box; under it, a heartbeat layer swells with horror mode. Nine effects: footsteps (two feet), E on an object, bumping into a wall or the furniture, a view switch, a room switch (a door creak), horror mode on (a sting) and off, and a light switch. `GameSounds.h` compares the game with the last frame and picks the sounds; without an audio device the game runs silently. |
| `external/` | GLAD, GLFW 3.5.1, GLM and miniaudio, copied from Project 1, and Assimp 6.0.6 (G6), trimmed to the folders the build needs. Only its glTF, OBJ and FBX importers are built. |
| `assets/models/` | The imported models (see `assets/README.md`). `RoomShell_LivingRoom/` and `RoomShell_Bedroom/` are the room-shell pieces (SC3), written by `tools/make_room_shell.py` (with `--textures` it also downloads their Poly Haven colour maps). `HiddenMessage/` is R-05, the message behind the picture frame, written by `tools/make_hidden_message.py`. |
| `docs/` | The requirements sheet and the project PDF, the Scene 1 layout (`docs/layouts/`), and the video script (`docs/video-script.md`) with its title cards (`docs/video/cards/`). |
| `tools/make_video_cards.ps1` | Rebuilds the video title cards with the team's names, the game's name and the credits (VD0). |
| `tools/make_hidden_message.py` | Writes R-05, the hidden message behind the picture frame (OB1): a textured square (`assets/models/HiddenMessage/`) with the words in the HUD's dot letters. Change `MESSAGE` at its top to change them. |
| `tools/make_scene2_plan.py` | Draws the Scene 2 top-down plan (`docs/layouts/scene2_bedroom_plan.svg`) for the bedroom layout, `docs/layouts/scene2_bedroom_layout.md` (ART2); its first lines say how to export the PNG. |

### Changes from the original files

- **`src/model/` headers:** `#include <glad/glad.h>` became the course's `<glad/gl.h>`, wrapped in `#ifndef GLAD_GL_H_`. GLAD's implementation sits outside its include guard, so including it a second time after `main.cpp` would define everything twice. Project 1's `Shapes.h` did the same.
- **`model.h` and `mesh.h`:**
  - `processNode` now applies each node's own transform. Without it, parts of four Scene 1 models land in the wrong place or at the wrong size: the chandelier, the Gothic cabinet and both clocks.
  - stb_image's implementation is compiled once in `stb_image.cpp` (G7), so `model.h` can be included from any `.cpp` file.
  - Create each `Model` after `gladLoadGL`, because it uploads textures.
  - Model paths are relative to the repo root, for example `assets/models/Sofa_01/Sofa_01_1k.gltf`. Both `/` and `\` work.
  - A missing model or texture file prints a warning instead of crashing: the model draws nothing, the texture is drawn white.
  - A mesh with no colour texture uses its material's colour (the chandelier's lamps) on a 1x1 white texture, instead of whatever texture was bound before it.
  - Glass (glTF `alphaMode` BLEND) is drawn after every opaque mesh, with blending, so both clock faces show through it. `Model::Draw` draws the opaque meshes and `Model::DrawTransparent` the glass; `Scene::draw` does both. Glass whose file gives no opacity is drawn at 35%, or at 12% if its material is named glass: Poly Haven's glass has a black colour picture, and at 35% the oil lamp's chimney looked like a black tube (SC5).
  - A BLEND material with no opacity of its own whose colour texture has an alpha channel is a cut-out, not glass (AS2): it is drawn with the opaque meshes, and `model.frag` throws away its pixels with alpha under 0.5 (`material.alphaCutoff`), so the doll's hair and veil have clean edges instead of the whole doll being see-through.
  - Each `Model` has a bounding `box` in its own coordinates, found from its vertices (G5).
  - Each mesh keeps its material's glow colour (glTF `emissiveFactor`), sent as `material.emissive` (LT1). Only the oil lamp's flame has one.
- **`Picking.h`:** Project 1's `laneAt` was removed because it used Project 1's lanes (`Config.h`).
- **`SoundEvents.h`:** it still lists Project 1's sounds (laser, aliens, crystals). Replace them with the house sounds in AU2.

## Build

These steps use the same tools as Project 1: VS Code, CMake and MinGW, from the course's `install_tools.py`.

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j 8
.\build\OpenGLStarter.exe
```

- **Run:** from the repo root, as above. Started from `build/` it also works: it moves up to the repo root to find `assets/` and `src/shaders/`.
- **First build:** it also compiles Assimp. That takes about 2 minutes with `-j 8` (8 parallel jobs), or 5 minutes or more without `-j`. Later builds only recompile our own files.
- **After pulling a change to `CMakeLists.txt`:** run the first line again.
- **Ninja:** works too, with `cmake -S . -B build -G Ninja`.
- The `build/` folder is ignored by git.

## Workflow

The workflow is the same as in Project 1:

- One branch per requirement: `feature/<owner letter>-<ID>-<short-name>`, for example `feature/c-ART1-living-room-layout`.
- Open a pull request into `main`. It needs one approval, then squash-merge.
- Update your row's status on the sheet when you start, block or finish something.
- Feature freeze: Thu Dec 10, 11:59 PM. After that, only fixes.

## First steps

The sheet's Plan tab has the full list:

- **A:** G1, G5, G7 and G8 are in: the window, the shared `Scene` and `SceneObject` structs with each object's model matrix, and the models drawn with their textures. Next: the lights (LT1) and the HUD layer (G10).
- **B:** G9, NV1-NV3, SC4 and CM1-CM3 are in: delta time, walking and turning, the walkable area, the first- and third-person cameras and the camera move. Furniture collision (NV5), scene switching (NV4) and the interaction system (IN1-IN4) are in too, built by C. Next: the test pass (TS1).
- **C and D:** room layouts (ART1, ART2) and the models (AS1, AS2), listed on the Assets tab. Scene 2's 14 models are in (AS2, by C): 9 from Poly Haven and 5 Sketchfab toys, whose authors are in `assets/README.md`.

## Credits

- `src/model/` comes from the course's Lab 4 template, which is based on LearnOpenGL by Joey de Vries (learnopengl.com).
- `src/engine/`, `src/ui/` and `src/audio/` come from our Project 1 repo.
- `external/assimp/` is the Open Asset Import Library (Assimp) 6.0.6 by the assimp team, under the BSD 3-clause licence in `external/assimp/LICENSE`.
- The models' sources and licences are on the sheet's Assets tab.
- The player model is "Middle aged man looking at a phone" by Karthik PK (Sketchfab), under CC BY 4.0: see `assets/README.md`.
