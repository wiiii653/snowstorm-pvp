# Asset pipeline

## Formats and ownership

- PNG textures; PCM WAV sound cues and streamed MP3 music; bitmap fonts.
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
the Python standard library. Legacy DejaVu font files are retained but unused.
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

Run `python3 tools/generate_arcade_audio.py` to reproduce 44 one-shots and three
four-second loops in `assets/audio/` (22.05 kHz mono signed PCM16). The Python
standard-library synth layers variable-duty pulses, triangle bass and seeded
filtered noise. Envelopes, pitch sweeps, arpeggios, vibrato, sample holding,
quantization and short echoes shape the cues. Each file peaks at 53% of full
scale. The three crunches in build.wav follow the eight-tick wall rise.
`client/SoundBank.def` provides filenames, priorities, limits and relative gains.
The stage and competition allowlist reads the second field of each SOUND row.
Keep its comma-space separators when editing the bank.

Build with tests or SNOWSTORM_BUILD_TOOLS enabled. From the repository root,
run `build/snowstorm_audio_preview assets/audio screenshots/audio/four-bots.wav`.
This device-free tool reads the generator's fixed 44-byte WAV headers, runs a
13-second four-bot rainy hill fixture and prints admitted cues. Its normalized
stereo mix uses live selection and priority logic, tick-level voice timing,
linear pitch resampling, simple pan and a two-second tail. It omits both MP3s
and approximates device mixing. Human listening with music remains pending.

For the [CTF preview](../screenshots/integration/ctf-four-bots.wav), run
`build/snowstorm_audio_preview assets/audio screenshots/integration/ctf-four-bots.wav --ctf`.
This uses a compact, prop-free test arena to exercise all five flag cues in
the same 13 seconds plus tail. The fixture exists only in the preview tool.

ArcadeAudio owns these optional buffers separately from
the texture ResourceManager. Missing cues log a diagnostic and remain silent.

ArcadeAudio streams the user-supplied `audio/winter-bell.mp3` for the title and
`audio/arcade.mp3` for gameplay using SFML Music. The default base volume is 25%. Both tracks loop.
Missing or invalid tracks log a diagnostic and leave that screen silent. No
additional audio dependency is used. See the asset manifest for provenance.

## Native arena art

Run `python3 tools/generate_snowfield.py` to recreate the 640×280
`assets/terrain/snowfield.png` tile sheet using the Python standard library.
ResourceManager loads the source image once. Lighting caches a nearest-sampled
texture by map style and projected geometry. It paints dithered light and
shadows, snowbanks and paths over the base before the dynamic layers render.
The title reuses the lamp-lit fence and bank. See `assets/terrain/README.md`.

## Character and object art

Character sprites retain editable code-native patterns: 28x36 standing/action cells and
48x48 slide cells. Eight walk poses per facing follow distance, with idle,
coat puffing, blinking, three throwing phases retaining walk legs, and reaction
poses. The original-inspired squat silhouettes use expressive faces, floppy caps,
oversized mittens and a waddling gait with pompom wobble.
Slides have six entry/glide/recovery poses in each of eight projected travel directions. See
`assets/sprites/README.md` for exact atlas rows and anchors.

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


SceneRenderer remaps slot colours and hides unused cap pixels before taking
the alpha mask for a white hit frame. The standing and sliding atlases cache
masks by slot. ArenaPixels batches scenery between player draws. ArcadeEffects
adds the clipped snowball cores to the trail pass before identity labels.
The HUD uses the same profile textures and embedded body masks as the menus.

## Competition assets

`tools/playtest.sh build --compo` calls `tools/compo_assets.py` in a fresh
staging directory. This Python 3 standard-library generator creates two
22.05 kHz mono PCM loops with sequenced oscillators, seeded percussion and
wraparound delay, plus a native 640x280 PNG snowfield. ArcadeAudio tries
the matching WAV path when the MP3 is absent. The competition archive
uses an explicit file list and its own [manifest](../packaging/COMPO_ASSETS.md).
The source assets and ordinary install are unchanged.

## Monitor shader

Edit the original GLSL 1.20 fragment source in `assets/shaders/monitor.frag`
directly. The client compiles it once through SFML and uses the same program
for Arcade and CRT. The five nearest samples come from the finished native
frame. The monitor mask uses output pixels. Clean bypasses the shader, as does
a shader load failure. The standard build, stage and competition packages copy
the source unchanged. Check all three styles with `--settings FILE --screenshot FILE.png`.

## Cabinet lettering

Run `python3 tools/cabinet_font.py` from the checkout to regenerate both
`assets/fonts/cabinet.png` and `client/BitmapFont.hpp`. The standard-library
script contains original hexadecimal row masks, with the highest used bit on
the left. The preview has 16 columns of 10×10 cells. The first seven rows
hold printable ASCII and left/up/right/down arrows, the next three contain
A–Z and digits, and the final row holds score digits and a colon. The generated
header embeds the same masks and metrics (5×7 body, 8×8 plate, 6×7 register,
one extra pixel of advance). Commit both outputs when changing the lettering.

The renderer batches integer rectangles from the header, so packaged builds
need no external font or PNG decoding for text. The PNG is a reference sheet.
MatchHud supplies the chrome and gold ramps. TitleEffects uses the plate masks
for both the bevel and snow contacts. The menu icons are hand-drawn masks in
MatchHud. No shading or animation is baked into the font.

## Village, harbor and yard

Run `python3 tools/generate_arenas.py` to write the three native JSON files.
The script rotates a sector four times, keeps spawn IDs in team order and
writes explicit hill positions. Edit the source sector to preserve symmetry.

Run `python3 tools/generate_pixel_assets.py` to regenerate the existing sheets
and `assets/sprites/arena_cover.png`. The latter uses `tools/arena_sprite_art.py`
and contains eight 108×54 cells in one column. The three cottage footprints,
two docks, crate stack and two conveyor orientations use the row order in
`client/ArenaArt.hpp`. These sprites share the ice cover's 12-pixel front,
depth sorting, powder and drips. The renderer fits each to the projected
rectangle and keeps ordinary ice for other dimensions. The F2 miniatures
draw directly from arena data and require no image files.

## Trophy Room art and sound

Run `python3 tools/trophy_icons.py` to regenerate the one-bit badges and podium
art in `client/TrophyIcons.hpp` and the Honey and Ink ramps in
`client/RewardRamps.inc`. PlayerSprite maps the generated atlas keys for
both coats and the Sun and Night cap bands. The two coat midtones bracket
the original six in greyscale. Player markers remain independent of colour.
ArcadeEffects draws Star crystals or Mint stripes on existing trail particles,
using the projectile owner's profile. Run `python3 tools/generate_arcade_audio.py`
to rebuild the bank including the rising trophy arpeggio. AudioDirector
emits the priority-six chime only when live results report new trophies.
ArcadeAudio holds it until Results, after any automatic highlight and any
active victory, draw or capture cue. The chime lowers the music briefly.
