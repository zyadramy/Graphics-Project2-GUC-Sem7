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
| `src/main.cpp` | The course OpenGLStarter, unchanged. It opens a window and draws one triangle. The game starts here (G1). |
| `src/model/` | The Lab 4 template's `camera.h`, `mesh.h`, `model.h`, `shader.h` and `stb_image.h`. |
| `src/engine/Font.h` | Project 1's bitmap font, for the button labels and hints (G10). |
| `src/engine/Picking.h` | Project 1's `pointInRect`, used by `Button.h`. |
| `src/ui/Button.h` | Project 1's on-screen button, a starting point for the four view buttons (VW1). |
| `src/audio/`, `src/game/SoundEvents.h` | Project 1's sound system, for the bonus (AU1, AU2). |
| `external/` | GLAD, GLFW 3.5.1, GLM and miniaudio, copied from Project 1, and Assimp 6.0.6 (G6), trimmed to the folders the build needs. Only its glTF, OBJ and FBX importers are built. |
| `assets/models/` | The imported models (see `assets/README.md`). |
| `docs/` | The requirements sheet and the project PDF, the Scene 1 layout (`docs/layouts/`), and the video script (`docs/video-script.md`) with its title cards (`docs/video/cards/`). |
| `tools/make_video_cards.ps1` | Rebuilds the video title cards with the team's names, the game's name and the credits (VD0). |

### Changes from the original files

- **`src/model/` headers:** `#include <glad/glad.h>` became the course's `<glad/gl.h>`, wrapped in `#ifndef GLAD_GL_H_`. GLAD's implementation sits outside its include guard, so including it a second time after `main.cpp` would define everything twice. Project 1's `Shapes.h` did the same.
- **`model.h`:**
  - `processNode` now applies each node's own transform. Without it, parts of four Scene 1 models land in the wrong place or at the wrong size: the chandelier, the Gothic cabinet and both clocks.
  - It defines `STB_IMAGE_IMPLEMENTATION`, so include it in one `.cpp` file only.
  - Create each `Model` after `gladLoadGL`, because it uploads textures.
  - Give model paths with forward slashes, relative to the repo root, for example `assets/models/Sofa_01/Sofa_01_1k.gltf`. With backslashes it can't find the textures.
- **`Picking.h`:** Project 1's `laneAt` was removed because it used Project 1's lanes (`Config.h`).
- **`SoundEvents.h`:** it still lists Project 1's sounds (laser, aliens, crystals). Replace them with the house sounds in AU2.

## Build

These steps use the same tools as Project 1: VS Code, CMake and MinGW, from the course's `install_tools.py`.

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j 8
.\build\OpenGLStarter.exe
```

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

- **A:** G6. Assimp is now in the build. Next, load one of the chosen Poly Haven models with its textures through `src/model/model.h`.
- **B:** movement, turning, first-person camera and boundaries on a placeholder floor (NV1-NV3, CM1, CM3, SC4).
- **C and D:** room layouts (ART1, ART2) and the models (AS1, AS2), listed on the Assets tab.

## Credits

- `src/model/` comes from the course's Lab 4 template, which is based on LearnOpenGL by Joey de Vries (learnopengl.com).
- `src/engine/`, `src/ui/` and `src/audio/` come from our Project 1 repo.
- `external/assimp/` is the Open Asset Import Library (Assimp) 6.0.6 by the assimp team, under the BSD 3-clause licence in `external/assimp/LICENSE`.
- The models' sources and licences are on the sheet's Assets tab.
