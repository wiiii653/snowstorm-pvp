# Asset sources and licenses

## Legacy DejaVu Sans (not used by the pixel renderer)

- File: `fonts/dejavu-sans.ttf`
- Author: DejaVu contributors; based on Bitstream Vera.
- Source: https://dejavu-fonts.github.io/
- License: Bitstream Vera font license and DejaVu public-domain changes; the full
  redistribution notice is included in `fonts/dejavu-license.txt`.
- Redistributed unmodified; copied from the local DejaVu font package.

## Arena and characters

Standing-player, sliding-player, and pine PNG sprites are original hand-authored pixel patterns in
`tools/generate_pixel_assets.py`. The bitmap font, lanterns, crates, ice cover,
snow, and HUD are original project code in `client/SceneRenderer.cpp`.
No third-party art or AI-generated images are used. See `sprites/README.md` for
atlas dimensions and reproduction instructions.

## Arcade sound cues

All eight WAV files in `audio/` are original project assets synthesized by
`tools/generate_arcade_audio.py`. No sampled recordings, imported music, or
third-party assets are used. Editable source and reproducible generation are
included in the repository.
