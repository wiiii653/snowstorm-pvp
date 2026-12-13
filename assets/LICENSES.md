# Asset sources and licenses

## Legacy DejaVu Sans (not used by the pixel renderer)

- File: `fonts/dejavu-sans.ttf`
- Author: DejaVu contributors; based on Bitstream Vera.
- Source: https://dejavu-fonts.github.io/
- License: Bitstream Vera font license and DejaVu public-domain changes; the full
  redistribution notice is included in `fonts/dejavu-license.txt`.
- Redistributed unmodified; copied from the local DejaVu font package.

## Arena and characters

Standing-player, sliding-player, and pine PNG sprites are original code-authored pixel patterns in
`tools/generate_pixel_assets.py` and `tools/player_sprite_art.py`. The bitmap font, trees, snowmen, ice cover,
snow, and HUD are original project code in `client/SceneRenderer.cpp`.
These sprites use no third-party art. See `sprites/README.md` for
atlas dimensions and reproduction instructions.

## Arcade sound cues

All eight WAV files in `audio/` are original project assets synthesized by
`tools/generate_arcade_audio.py`. These cues use no sampled recordings or third-party assets. Editable source and reproducible generation are
included in the repository.


## User-supplied music

- `audio/winter-bell.mp3`: “Winter Bell Loop,” embedded artist `ognjen78`.
- `audio/arcade.mp3`: “Arcade Bell,” embedded artist `ognjen78`.
- Supplied by the project owner. Embedded metadata identifies both as made with
  Suno, created on 2026-10-15 and 2026-10-16 respectively.
- No separate license or redistribution terms were supplied with these files.
  This provenance record does not assert a license grant.

## Generated snow terrain

- File: `terrain/snowfield.png`.
- Created for this project with OpenAI built-in image generation on 2026-10-20.
- No external reference images were supplied. AI-generated output; no third-party
  source license or attribution requirement was supplied by the tool.
- Full generation prompt and integration notes: `terrain/README.md`.

## Cabinet display

`shaders/monitor.frag` is original Snowstorm PvP project source, authored
directly in GLSL for the client and distributed on the same terms as the
client code. It contains no third-party shader code or textures.

## Cabinet bitmap family

`fonts/cabinet.png` and `client/BitmapFont.hpp` are original Snowstorm PvP
project artwork generated from the hand-authored masks in
`tools/cabinet_font.py`. They follow the same terms as the project source.
No third-party glyphs or font data are included. No additional attribution
is required.
