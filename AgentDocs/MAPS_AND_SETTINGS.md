# Maps and match settings

## Tutorial and Practice

On an interactive launch without a settings file, Snow School offers Tutorial
or Maybe Later. Enter/A accepts the selected row. Escape/B dismisses the offer.
Either response writes settings, so the offer only repeats if saving fails or
the file is deleted. Demo and controller diagnostics bypass the offer.

Tutorial is always available on the title. P1 uses their keyboard or first pad.
The prompts follow the last input, including rebound controls. Move, aim at P2,
hold fire for three shots (tap three times if keyboard repeat is off), block
an incoming shot with a wall, slide into or past a shot, collect and throw a
giant snowball, then hold the ring alone for a second. Finish the 60-second
Easy duel to earn the last star, regardless of who wins. Escape or Start/Options
opens retry, skip, previous lesson and title choices. Skipping gives no star.
The optional version 1 integer `tutorial_stars` uses bits 0 through 7 in lesson
order and defaults to zero. A replay keeps earned stars.

Practice uses the selected map, mode and timer. Adjust Bots (1 or 3 in Capture the Flag, otherwise 1–3), Difficulty,
Arena and Mode with arrows or the D-pad. Enter/A starts a round. Pause and
choose Practice Setup to change these values and restart, or cancel to keep
the current round. P1 stays human. Capture the Flag assigns P2 and P4 to
team B and P3 to P1’s team A when those slots are active. Results keep
Replay below Rematch and Practice Setup below Replay. The target exceeds the maximum possible
score in any configured round. Survival still ends on elimination. Neither
training mode writes match logs or replaces the saved local roster.

## Playing and saving

F2 opens match setup and pauses the current match. Use Up/Down to select a row,
Left/Right to change it, Enter to save and start a fresh match, or Escape/F2 to
cancel to the originating menu or paused match. Escape then resumes a paused match.
D-pad/left stick selects and changes values; Cross/A or Start applies, Circle/B
cancels. Applying clears scores, entities, effects, timers, and held inputs.
Enter/A on the Players row opens the profile editor. Saving there returns to
setup and preserves the current match. An invalid map or failed settings save
keeps the existing match intact and the draft open.

Options are arena, score limit (1..50 in Free for All and Capture the Flag, 1..100 in King of the Hill), duration (30..1800 seconds in 30-second
steps), movement/aim radial deadzones (0..50%), combat animations, and window
pixel scale (1..4). The default remains 10 points / 300 seconds / 18% movement /
22% aim / animations on / 2x window size. The default arena is Frosty Crossroads;
Frosty Clearing and Frosty Crossroads have no permanent rectangular cover. These
two open arenas contain six holiday props with different layouts.
The bundled LDtk map also has an empty Collision layer. Custom map collision
rectangles remain supported; temporary player-built snow walls are unchanged.

**Player Count** selects two (default), three or four participants. P1 and P2
choose Human/Keyboard, Human/Controller or CPU Easy/Normal/Hard. P3 and P4
choose Human/Controller or a CPU level. F2 shows unassigned controller slots.
Press Start/Options on an idle mapped controller to fill a vacancy, then release
the controls. Required pads must be assigned to start. Two-player title
Left/Right still toggles P2 Human/Computer for the session.

Capture the Flag allows only two or four players. Switching from three players
in F2 keeps P1–P3 and adds P4 as a CPU at the current default difficulty.
The same migration applies when loading a version 1 file with
`"match_mode":"capture-the-flag"` and `"player_count":3`. P4 uses
`ai_difficulty` (Normal by default) after any P2 slot override, replacing
any inactive P4 input choice. The next save writes four players. Switching
modes again keeps four players.

Capture the Flag uses the first two spawns in ID order as bases. They must be
more than 1.7 units apart, with a shared route from all spawns. No extra map
fields are needed. Quick selects two captures in 180 seconds and Standard
three in 300. Presets save as `match_preset` and custom limits are independent
of player count. An omitted score defaults to three.

Last Snowman Standing hides the score row. Its presets select Quick (180 seconds)
or Standard (300 seconds). Free for All uses Quick (5 points/180 seconds) and
Standard (10/300). King of the Hill Quick lasts up to 180 seconds and targets
30, 20 or 15 points for two, three or four players respectively. Standard lasts
up to 300 seconds and targets 60, 40 or 30. Changing Player Count updates
the selected preset immediately. Editing score or time in KotH selects Custom
and keeps both limits fixed across player counts.
Changing mode carries the selected preset to the new mode. Custom limits stay
editable and show Custom. The target is capped at the destination mode's limit
if a custom score is higher. Older KotH files with explicit 5- or 10-point
targets retain them as custom targets, with the current one-second point rate.

KotH saves include `match_preset`. Values `quick` and `standard` resolve both
limits from the preset and `player_count` on load. Use `custom` to specify
`score_limit` and `duration_seconds` directly, even for values matching a
preset. Without this field, the complete legacy pairs 30/180 and 60/300
load as Quick and Standard. Other explicit scores remain custom. An omitted
score defaults to the Standard target for the selected count.

Other rows select keyboard firing (Hold or Press by default, or Press Only), slide
balance (Classic by default, or Tactical), and weather. Classic uses three rapid shots and
a 90-tick cooldown; Tactical uses one rapid shot and a 150-tick cooldown. Both
use the same weather-dependent duration, speed, immunity, and collision rules;
the clear-weather baseline is 36 ticks.

Settings load from `$XDG_CONFIG_HOME/snowstorm-pvp/settings.json`, or
`$HOME/.config/snowstorm-pvp/settings.json`. Without either environment variable,
the fallback is `settings.json` beside the executable. Startup uses defaults if
no settings file exists; it never creates one implicitly. F2 Enter saves using a
temporary sibling file and rename. Existing malformed settings fail startup with
a diagnostic; fix the file or select another path using `--settings FILE`.

```sh
./build-debug/snowstorm_client --settings /tmp/snowstorm-settings.json --save-settings
./build-debug/snowstorm_client --settings /tmp/snowstorm-settings.json
```

The first command writes defaults (or rewrites that file's existing valid settings)
and exits without creating a graphics context. The version-1 settings fields are
`version`, `map`, `level`, `match_mode`, `score_limit`, `duration_seconds`, `movement_deadzone`,
`aim_deadzone`, `animations`, `pixel_scale`, `opponent`, `keyboard_auto_fire`,
and `slide_balance`. `keyboard_auto_fire` is a strict boolean, default true;
`slide_balance` accepts `"classic"` (default) or `"tactical"`. Missing new fields
use those defaults. `opponent` is
`"human"` (default) or `"computer"`; other values/types are rejected. Existing
settings without this field continue to select Human. Only `version: 1` is required;
omitted fields use defaults. `level` is an optional LDtk level identifier.

The first row in F2, **Mode**, selects Free for All, King of the Hill, Last Snowman Standing or Capture the Flag.
`match_mode` saves `free-for-all` (default), `king-of-the-hill`,
`last-snowman-standing` or `capture-the-flag`. Legacy `points` and `last_snowman_standing` still load. The optional strict boolean `present_drops` overrides the
mode default. When omitted, drops are on in King of the Hill and off in all
other modes. Changing Mode in F2 restores that mode's default until toggled.
`objective_seed` is an optional integer from 0 to 2147483647 (default 0).
It seeds both objective sequences independently of `weather_seed`.
Version 1 files without these fields retain Free for All with drops off.

Additional optional fields are `ai_difficulty` (`easy`, `normal`, `hard`; default
`normal`), `music_volume` (integer 0..100, default 25), `effects_volume` (0..100,
default 35), `ui_scale` (1 or 2; default 1), `rumble` (`off`, `low`, `normal`, default
`normal`), `auto_replay` (boolean, default true), `screen_shake` (boolean, default true) and `display_style` (`clean`, `arcade`
or `crt`, default `arcade` even for legacy files). UI scale is independent of window
pixel scale. [Accessibility](ACCESSIBILITY.md) is available through F4 and menus;
it saves presentation/input preferences without starting a fresh match.
Difficulty is a per-slot F2 match choice and P2's level also appears on the two-player Computer title entry.

The optional integer `player_count` is 2..4 (2 or 4 in Capture the Flag after migration). The optional `slots` array uses
P1 through P4 order. Each supplied entry has a `type` (`"human"` or
`"computer"`), a `difficulty` (`"easy"`, `"normal"`, or `"hard"`), and an
optional `controller_only` boolean. That flag defaults false for P1/P2 and is
always true for human P3/P4. Omitted entries use defaults and any available
legacy P2 `opponent` and `ai_difficulty` values. A supplied P2 slot takes
precedence over the legacy fields. Saving writes both forms.

The optional `players` array uses slot order P1 through P4.

```json
{
  "version": 1,
  "players": [
    {"name": "BRISK", "colorId": "pink", "hatId": "stripe"},
    {"name": "HOLLY", "colorId": "green", "hatId": "contrast"}
  ]
}
```

Names accept up to ten bitmap characters drawn from ASCII letters (folded to
uppercase), digits, spaces, and `- / . : +`. Unsupported characters are dropped and outer
spaces are trimmed. An empty result uses the slot default. P2's role names
`P2` and `CPU` follow the opponent selection; a personal name survives a switch.
Base colour IDs in cycle order are `blue`, `orange`, `green`, `pink`, `red`, `purple`.
Base hat IDs are `classic`, `stripe`, `contrast`. Missing or malformed profiles and
unknown field values fall back per field. Defaults are P1/blue/classic and
P2 (CPU for computer)/orange/classic, P3/green/stripe, and P4/pink/contrast.
A duplicate colour advances to the next unused palette in cycle order, wrapping
after purple. Extra profile entries are ignored. Saving writes four slots and
retains version 1 compatibility.

If `players` is absent, a legacy `outfits` object with `p1`/`p2` strings
migrates to the matching profile colours. Legacy objects require distinct
colours. Saving writes only `players`. Older profile colour IDs `mint`,
`plum`, `gold`, and `slate` map to `green`, `pink`, `red`, and `purple`
respectively. Names and cap choices carry forward.

`weather` accepts `dynamic` (default), `clear`, `rain`, `snow`, or `blizzard`.
`weather_seed` is an integer 0..2147483647, default 0. F2 selects the mode; JSON
can set the reproducible phase/wind seed. Missing fields enable Dynamic in local
matches. Accessibility preserves these match choices. See [weather](WEATHER.md)
for phase timing, melting, slide durations and wind rules.

`keyboard_bindings` is an optional object with `p1`/`p2` objects containing any of
`up`, `down`, `left`, `right`, `throw`, `build`, `slide`, `aim_lock`. Values are
uppercase key names from `core/Input.hpp`, for example `SPACE`, `H`, `LCTRL`, or
`NUMPAD0`. Omitted actions retain defaults. Keys must be supported and globally
unique across both players; M/Q/R and menu/function keys are reserved. Interactive
capture swaps conflicts automatically. Manual JSON must specify both sides of a
swap together. Unknown players/actions, wrong types, duplicate or reserved keys
are rejected.

`controller_bindings` uses the same `p1`/`p2` structure with `throw`, `build`, `slide`
arrays. Each contains one or more of `A`, `B`, `X`, `Y`, `LB`, `RB`, `LT`, `RT`,
`LS`, `RS`. Arrays must be nonempty with no duplicate or overlapping controls
within a player's three actions. Omitted actions retain defaults; menu/stick-axis
bindings are fixed. Example overrides with no default conflicts:

```json
{
  "version": 1,
  "ai_difficulty": "easy",
  "music_volume": 20,
  "effects_volume": 40,
  "ui_scale": 2,
  "keyboard_bindings": {"p1": {"throw": "SPACE"}},
  "controller_bindings": {"p2": {"throw": ["Y"]}},
  "outfits": {"p1": "green", "p2": "purple"}
}
```

CMake stages `data/` beside the client executable. `--data DIR` overrides it;
relative settings map names resolve under `DIR/maps/`. Absolute map paths work.
`--map FILE` overrides the current arena and `--level ID` chooses an LDtk level;
these persist only when settings are saved. F2 cycles `.json`/`.ldtk` files in the
maps directory and the current custom map. Changing maps clears the level choice;
multi-level custom projects should select their level through the CLI/settings.

## Native JSON maps

Focus Arena in F2 to browse five previews at a time. Left/Right changes the
selection and Up/Down returns to adjacent setup rows. Each miniature uses
the loaded cover, holiday props and spawn positions. Gold marks the first two
spawns (CTF bases). Invalid files keep their place with a preview warning.
The current file and LDtk level still use the version 1 settings fields.

All six cover layouts have four spawns, rotationally symmetric cover and
routes around the outside as well as through the center.

| Arena | Layout and choices |
| --- | --- |
| `snowfort-courtyard.json` | L-shaped bunkers protect approaches to an open courtyard; wide outer flanks bypass the bunkers. |
| `split-ridge.json` | Broken horizontal ridges split the arena into lanes; cross through the middle or around either end. |
| `polar-loop.json` | Central cover offers a shortcut between its halves, with outer loops and flank baffles. |
| `candy-cane-village.json` | Cottages funnel close fights into a plaza. Hills rotate between the plaza and four outer lanes. |
| `frozen-harbor.json` | Long shots cross the bay. Four docks screen the outer routes. Ice has normal movement. |
| `workshop-yard.json` | Crates and stationary conveyors surround one fixed central hill. Cut diagonally between bases. |

Route checks use player clearance and verify all spawns remain connected even
with the center excluded. AI completion checks exercise all levels. These
establish navigability; human match balance still needs [playtesting](LOCAL_PLAYTEST.md).

See `data/maps/frosty-crossroads.json` and `frosty-clearing.json`. Version 1:

```json
{
  "version": 1,
  "id": "example",
  "name": "EXAMPLE",
  "size": [24, 24],
  "obstacles": [{"id": 1, "x": 10, "y": 10, "width": 4, "height": 4}],
  "spawns": [{"id": 0, "x": 4, "y": 4}, {"id": 1, "x": 20, "y": 20}]
}
```

Coordinates are world units, not pixels. V1 intentionally fixes the arena at
24x24 for the existing camera/grid. IDs must be unique within each category and
fit a nonnegative signed 32-bit integer. The arena ID uses 1..64 lowercase letters,
digits, hyphens or underscores; names use 1..40 printable ASCII characters.
At most 576 finite, positive, nonoverlapping cover rectangles fit inside the arena.
There must be 2..16 spawns, with nonoverlapping 0.35-radius footprints clear of
cover and arena edges. Validation sorts authored spawns by stable ID. The
first two to four start the active slots and any additional authored positions
remain valid respawn candidates. The eight native arenas provide four symmetric
spawns. Legacy JSON/LDtk maps with fewer positions generate missing starts
in memory. A half-unit swept grid finds cells reachable from all authored
spawns with clearance. Each added spawn maximizes distance to its nearest
existing spawn, with stable grid order for ties and at least two units of
spacing. If there is too little connected space, F2 keeps the draft open and
reports the map error. Two-player maps keep their original spawn set.
Respawns maximize the distance to the nearest living opponent, breaking ties
by spawn ID. All spawn footprints prohibit building.

```sh
./build-debug/snowstorm_client --validate-map data/maps/frosty-crossroads.json
./build-debug/snowstorm_client --map data/maps/frosty-clearing.json
```

Validation runs without a display or controller initialization. Files larger
than 2 MiB, unsupported versions and invalid geometry fail with an error.

### Hill points and gift sites

Native maps may include `"hill_points": [{"x": 8, "y": 12}, {"x": 16, "y": 12}]`.
LDtk accepts optional `HillPoint` entities in the existing `Spawns` layer.
They use cell centers and require no fields. LDtk-to-JSON export preserves them.
Array/entity order is part of the seeded hill sequence. Duplicate coordinates
are collapsed. A lone valid point is a fixed hill.

For King of the Hill, each authored point needs room for a 1.6-unit circle free
of the arena edge, permanent cover and holiday props, with a path from every
spawn. If points are absent or empty, World generates valid sites. It searches
swept half-unit grid links with player clearance and intersects the reachable
sites from all spawns. The search is conservative on very narrow custom passages.
Invalid authored sites or maps with no suitable hill fail King of the Hill setup.
Gifts use the same common reachability search and a 0.45-unit footprint. Drops
recheck routes when temporary walls are present and skip the interval if no valid
site remains. Walls cannot overlap a current gift.

### Holiday props

Native JSON maps may include an optional `props` array. Omitted or empty arrays
produce no holiday obstacles. For example:

```json
"props": [{"id": 3, "x": 6, "y": 8, "kind": "snowman"}]
```

Supported kinds are `tree`, `bulbed-tree`, and `snowman`. Each circular footprint
has radius 0.65 units. At most 64 props are accepted, with unique IDs from 3 to
2147483647, sorted by ID. Validation rejects nonfinite positions, footprints
outside the arena, overlaps with static cover/other props, and spawn overlap.
Runtime bulb/reaction state belongs to the match and resets on rematch/setup;
export saves only prop definitions. Dynamic snowball/wall IDs start above the
largest prop ID. The bundled crossroads uses a distinct holiday-prop layout. The current LDtk import contract does not import holiday
props; export an arena to native JSON and add its optional `props` array to use them.

## Editing with LDtk

Open `data/maps/frosty-crossroads.ldtk` in [LDtk](https://ldtk.io/). It is an embedded
1.5.3-format project with no external tilesets or artwork. Paint value 1 in the
`Collision` IntGrid layer for cover; value 0 is walkable. Place `PlayerSpawn`
entities in `Spawns`, assigning a unique integer `SpawnId`. The first two IDs are
initial players. The sample's spawn centers are 4.5/19.5 rather than the native
JSON map's 4/20, keeping both layouts symmetric on their respective grids.

Supported import contract:

- One world, embedded levels, no layer offsets.
- Exactly one `Collision` IntGrid and one `Spawns` Entities layer, each 24x24
  cells, with consistent level dimensions. Grid size may be 1..256 pixels.
- Collision values 0/1; other values fail. Adjacent identical horizontal cover
  runs merge vertically into rectangles. Imported IDs follow stable scan order.
- Spawn `__grid` coordinates become world cell centers (+0.5); `SpawnId` supplies
  the stable ID. Extra layers/entity types are ignored.
- Multiple levels require `--level IDENTIFIER`; external levels and multi-world
  projects are rejected. Revalidate after saving in newer editor versions.

```sh
./build-debug/snowstorm_client --validate-map data/maps/frosty-crossroads.ldtk
./build-debug/snowstorm_client --map data/maps/frosty-crossroads.ldtk
./build-debug/snowstorm_client --map data/maps/frosty-crossroads.ldtk --export-map /tmp/arena.json
```

Export writes the normalized native format and exits without graphics. The sample
passes LDtk's official JSON schema and importer tests; opening/editing it in the
LDtk editor still requires a manual check. The game never writes back to `.ldtk`.

## Presentation feedback

Tweeny eases shot recoil over 6 ticks, damage tint over 8 ticks, and a floating
score popup over 15 ticks. Effects observe accepted simulation changes after each
fixed step, read no wall clock, freeze during pause, and reset on rematch/setup.
They never modify collision, aim, damage, movement, or match timing. The animations
setting disables these three effects; existing ambient poses/impact pixels remain.

See [third-party provenance](../third_party/README.md) for pinned MIT sources.

The optional boolean `match_log` defaults to false when absent, including in
legacy settings. F4 saves it with the other local preferences. The client
`--match-log` flag enables logging for that run without editing the preference.
Completed local matches append to `matches.jsonl` beside the settings file.
For `capture_the_flag`, `winner_slot` is null. The log adds `winner_team` (A,
B or null for a draw), `team_scores` keyed by letter and each player's
`team`. A player's `score` counts personal captures.

## Offline careers

Settings version 1 accepts two more colour IDs (`honey`, `ink`), two more
hat IDs (`sun`, `night`), `trailId` (`snow`, `star`, `mint`) and `podiumId`
(`plain`, `crown`, `halo`) per player. Missing trail and podium fields use
snow and plain. The client checks earned items at startup and after reset.
Duplicate colours fall back to unused base colours.

`progress.json` lives beside settings, or `career.json` when the settings
filename itself is progress.json or progress.json.bak. Version 2 stores four
profiles in slot order. Renaming a slot preserves its career. Played and won
arrays follow FFA, hill, survival and CTF order. Totals, best values and
weather/map masks determine trophies and unlocks. The eight map bits follow
Frosty Crossroads, Frosty Clearing, Polar Loop, Snowfort Courtyard, Split Ridge,
Candy Cane Village, Frozen Harbor and Workshop Yard. Reading version 1 sets
`legacyTour` for a complete five-bit map mask, preserving the original award.
The next successful save writes version 2. No personal names are
written there. A completed local match with humans commits via a closed
same-directory temporary file and rename. A validated prior save is kept
as `.bak` (the first save seeds both). An unreadable or unsupported file
falls back to backup, then fresh careers. A failed save shows an error on
results and retains in-memory totals. Use one client per settings directory.
See [Trophy Room](PLAYER_STYLE.md#trophy-room) for credit rules.
