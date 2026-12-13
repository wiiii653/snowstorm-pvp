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
client ResourceManager owns the standing/slide player atlases in `assets/sprites/`.
Trees and snowmen use editable native-pixel geometry in SceneRenderer; the old
pine PNG is retained as a legacy asset and is no longer loaded.
The original pixel patterns and palettes are editable in
`tools/player_sprite_art.py` (players) and `tools/generate_pixel_assets.py` (entry
point and legacy pine); running the latter regenerates PNGs using only
the Python standard library. Bitmap lettering and remaining pixel geometry are
in `client/SceneRenderer.cpp`. Legacy DejaVu font files are retained but unused.
Outfit recolouring matches the seven exact team colours of the shipped P1 Blue
and P2 Orange palettes. If `palette()` in `player_sprite_art.py` changes, update
`client/PlayerSprite.hpp` to match, or those pixels will no longer recolour.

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

The board uses `assets/terrain/snowfield.png`, generated with the built-in image
generation tool. Its prompt and provenance are recorded alongside the asset.
ResourceManager loads it once; the renderer maps it across the board with nearest
filtering and a pale overlay to preserve player/projectile contrast. Character
sprites retain editable code-native patterns: 28x36 standing/action cells and
48x48 slide cells. Eight walk poses per facing follow distance, with idle,
coat puffing, blinking, three throwing phases retaining walk legs, and reaction
poses. The original-inspired squat silhouettes use expressive faces, floppy caps,
oversized mittens and a waddling gait with pompom wobble.
Slides have six entry/glide/recovery poses in each of eight projected travel directions. See
`assets/sprites/README.md` for exact atlas rows and anchors.

## Competition assets

`tools/playtest.sh build --compo` calls `tools/compo_assets.py` in a fresh
staging directory. This Python 3 standard-library generator creates two
22.05 kHz mono PCM loops with sequenced oscillators, seeded percussion and
wraparound delay, plus a native 640x280 PNG snowfield. ArcadeAudio tries
the matching WAV path when the MP3 is absent. The competition archive
uses an explicit file list and its own [manifest](../packaging/COMPO_ASSETS.md).
The source assets and ordinary install are unchanged.


## Character and object art

Run `python3 tools/generate_pixel_assets.py` from the repository root. Native
cell sizes, feet anchors and row order are unchanged. The generator cuts coat
bevels in screen space after mirroring and baking diagonals. Both banks retain
the seven profile keys. Three additional RGB keys (`141737`, `fafeec`, `a8d3d6`)
encode outline, light and shade of a smaller second pompom on otherwise empty
pixels. The client hides those pixels for slots 1–2. Slots 3–4 use the same
source banks with both pompoms visible. Cache by full slot, palette, cap and
atlas. See [sprite layout](../assets/sprites/README.md).

Pines, snowmen, walls, gifts, hill markers and reticles are native-pixel meshes
in `client/SceneRenderer.cpp`. Snowball cores in `client/SnowballArt.hpp` use the
existing clipped effect batch. No extra textures or third-party assets are needed.
