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
`tools/generate_pixel_assets.py` and `tools/player_sprite_art.py`. Trees, snowmen, ice cover,
snow, gifts, wall, hill and marker art, and combat effects are original project code in
`client/SceneRenderer.cpp` and `client/ArcadeEffects.cpp`. Portrait frames,
menus and title geometry are project artwork in the client renderer,
`client/MatchHud.cpp` and `client/TitleEffects.cpp`. The two snowball cores are original pixel geometry
in `client/SnowballArt.hpp`.
These sprites use no third-party art. See `sprites/README.md` for
atlas dimensions and reproduction instructions.

## Arcade sound cues

All 46 effect and weather WAV files in `audio/` are original project assets synthesized by
`tools/generate_arcade_audio.py`. These cues use no sampled recordings or third-party assets. Editable source and reproducible generation are
included in the repository. The listening sample in
`screenshots/audio/four-bots.wav` mixes only these assets, using
`tools/AudioPreview.cpp` and a scripted bot match.

## User-supplied music

- `audio/winter-bell.mp3`: “Winter Bell Loop,” embedded artist `ognjen78`.
- `audio/arcade.mp3`: “Arcade Bell,” embedded artist `ognjen78`.
- Supplied by the project owner. Embedded metadata identifies both as made with
  Suno, created on 2026-10-15 and 2026-10-16 respectively.
- No separate license or redistribution terms were supplied with these files.
  This provenance record does not assert a license grant.

## Generated snow terrain

- File: `terrain/snowfield.png`.
- Original procedural pixel art by the project, generated from
  `tools/generate_snowfield.py` without third-party images or libraries.
- See `terrain/README.md` for reproduction. The bank, lamps, snow tracks
  and lighting are original client geometry in `client/Lighting.cpp`.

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
