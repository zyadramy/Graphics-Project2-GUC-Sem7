# Assets

Put each model in its own folder: `assets/models/<model name>/`, with its 1k textures next to it.

Every model is listed on the **Assets** tab of `docs/GUC_Project2_Requirements_Sheet_v5.xlsx`, with its source link and licence.

- Poly Haven models are CC0 (no credit needed). Download the glTF with 1k textures, not the FBX: some FBX downloads have `.exr` texture files, which `stb_image` can't read.
- Check each model's size against the dimensions on its Poly Haven page: some glTF files load at the wrong scale.
- Sketchfab models are usually CC-BY: write the author on the Assets tab so the video can credit them.
- `models/tv_stand/` (SC1) isn't downloaded: it's a box we wrote, textured with the colour map in `models/wooden_bookshelf_worn/`, so keep that folder.
- `models/football/football_1k.gltf` (S2-02, AS2) is edited: Poly Haven's file has two balls side by side, deflated and inflated, and its scene's node list now keeps only the inflated one (node 1). The rest of the file, its `.bin` and its textures are as downloaded.

The submission zip doesn't need assets (PDF p5), but the team shares them through this folder.

## Credits

- `models/middle_aged_man_looking_at_a_phone/`, the player model (PL1): "Middle aged man looking at a phone" (https://sketchfab.com/3d-models/middle-aged-man-looking-at-a-phone-dc1d65495a4941e38da42d2104bbcf8e) by Karthik PK (https://sketchfab.com/kunjupk2010), licensed under CC BY 4.0 (http://creativecommons.org/licenses/by/4.0/). Its `license.txt` is in the folder, and the video's thank-you card names him (VD0).
  - It keeps its 2k texture: one texture covers the whole person, and the third-person camera is close to him.
- The Poly Haven models are CC0, so they need no credit.
