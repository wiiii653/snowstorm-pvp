# Asset pipeline

## Formats and ownership

- PNG textures; PCM WAV sound cues and streamed MP3 music; TTF fonts.
- Version-1 JSON maps and embedded LDtk import; see [maps and settings](MAPS_AND_SETTINGS.md).
- Client ResourceManager owns cached textures, fonts, and audio buffers. Entities
  store logical asset IDs only; shared simulation never loads rendering assets.
- Shared map data lives in `data/maps/`; presentation assets live in `assets/`.

Use lowercase descriptive filenames and stable logical IDs. Avoid absolute paths
and dependence on the current working directory. The client resolves a configured
asset root. Currently the default is the `assets/` folder beside the executable;
`--assets DIR` overrides it. CMake stages this folder on each client build. The
client ResourceManager owns the standing/slide player atlases and pine texture in `assets/sprites/`.
The original pixel patterns and palettes are editable in
`tools/generate_pixel_assets.py`; running that script regenerates PNGs using only
the Python standard library. Bitmap lettering and remaining pixel geometry are
in `client/SceneRenderer.cpp`. Legacy DejaVu font files are retained but unused.

## Map contract

A versioned map defines its ID, world bounds, static collision rectangles, and
stable-ID spawn locations. Coordinates use world units, independent of texture
pixels and isometric projection. Validate finite values, positive dimensions,
bounds, unique IDs, nonoverlapping valid spawn footprints, and enough spawns for
the two-player local MVP. Additional player counts follow later. Future network peers must agree on the map version/content identity
before starting a round. The implemented JSON/LDtk contracts and validation limits are in [maps and settings](MAPS_AND_SETTINGS.md).

## Loading and failure

Load and validate required resources at startup or screen transitions, outside the
simulation tick. Missing required maps/fonts/textures cause a clear error screen
or startup failure. Optional audio may fall back to silence with a diagnostic.
Placeholder art is acceptable and must follow the same loading paths.

## Licensing

Record source, author, license, and required attribution for each imported asset
in `assets/LICENSES.md` when assets are introduced. Commit only redistributable
files. Keep editable originals separately if size warrants it; document conversion
commands and do not commit generated caches.

## Pixel-art rendering

Use a 640x360 offscreen render texture, whole-pixel positions, and unsmoothed sprite
textures. Present it with nearest-neighbor integer enlargement and centered margins
when necessary. Small windows below the native resolution use nearest-neighbor
reduction. Keep gameplay coordinates and fixed ticks independent of pixel snapping.
Do not blend smooth vector text or filtered sprites into the retro scene.

## Original arcade sounds

Run `python3 tools/generate_arcade_audio.py` to reproduce the eight short
22.05 kHz mono PCM WAV cues in `assets/audio/`. The generator uses deterministic
noise and triangle oscillators with attack/release envelopes, with no third-party
samples or dependencies. ArcadeAudio owns these optional buffers separately from
the texture ResourceManager; missing cues log a diagnostic and remain silent.

ArcadeAudio streams the user-supplied `audio/winter-bell.mp3` for the title and
`audio/arcade.mp3` for gameplay using SFML Music. Both loop at 25% volume;
missing or invalid tracks log a diagnostic and leave that screen silent. No
additional audio dependency is used. See the asset manifest for provenance.

The original snow/ice board tile patterns are drawn by `snowTile` in
`client/SceneRenderer.cpp`, using integer-pixel geometry and a fixed coordinate
hash for variation. No external textures or runtime randomness are required.
