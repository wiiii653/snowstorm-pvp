# Original pixel art

Rebuild with `python3 tools/generate_pixel_assets.py` from the repository root.
The standard-library-only generator stores the editable pixel patterns and palette.
PNG output is deterministic; no image-generation service or external art is used.

- `players.png`: 64x96 RGBA atlas. Each cell is 16x24 pixels. Columns are front,
  back, right, and left. Rows are blue pose 0/1 followed by orange pose 0/1.
- `pine.png`: 20x32 RGBA sprite with a transparent background.
- The 5x7 bitmap alphabet, ice cover, snow tiles, lanterns, crates, and HUD are
  authored in `client/SceneRenderer.cpp`.

Render at 640x360, without smoothing. Sprite placement snaps to whole internal
pixels. Use integer upscaling and letterboxing to avoid uneven pixels. Windows
smaller than the internal resolution use nearest-neighbor downscaling as a fallback.
