# Original pixel art

Rebuild with `python3 tools/generate_pixel_assets.py` from the repository root.
The standard-library-only generator stores the editable pixel patterns and palette.
PNG output is deterministic; no image-generation service or external art is used.

- `players.png`: 64x192 RGBA atlas. Each cell is 16x24 pixels. Columns are front,
  back, right, and left. Rows are blue poses 0–3 followed by orange poses 0–3.
- `players_slide.png`: 256x64 RGBA atlas with 32x32 cells. Columns are down/up
  overhead poses, right/left side profiles, then down-right, down-left, up-left,
  and up-right diagonal poses. Rows are blue then orange. These
  feet-first slide poses use native pixels and follow projected slide direction,
  independently of aiming.
- `pine.png`: legacy 20x32 RGBA sprite, retained for reference. Current trees
  use layered branch geometry in `client/SceneRenderer.cpp`.
- The 5x7 bitmap alphabet, ice cover, snow details and HUD are
  authored in `client/SceneRenderer.cpp`.

Render at 640x360, without smoothing. Sprite placement snaps to whole internal
pixels. Use integer upscaling and letterboxing to avoid uneven pixels. Windows
smaller than the internal resolution use nearest-neighbor downscaling as a fallback.
