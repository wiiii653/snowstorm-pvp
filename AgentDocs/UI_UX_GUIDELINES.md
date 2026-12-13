# UI and UX guidelines

## Presentation

Use retro pixel art with hand-authored sprites, 5x7 bitmap lettering, and a
restricted winter palette with strong contrast between snow, players, projectiles,
and cover. Distinguish players with outlines/icons as well as color. CTF uses team letters alongside cyan and gold; never depend on red/green alone.

Project the flat world with an axis-aligned orthographic ground plane so the arena
fills almost the full window, leaving narrow margins for the HUD. Keep horizontal
and vertical board edges straight, with no shear or cross-axis drift. Object height
uses a vertical screen offset for a pixel-art 2.5D look. Keep the whole arena visible on one shared
camera; all players must remain visible. Collision and facing use world coordinates.
Do not make gameplay speed or aiming depend on viewport size or render frame rate.

The ground cache combines map colour, fixed shadows and light pools. Tracks,
moving shadows, puddles and placement guides stay below depth-sorted scenery.
Draw hit and knockout effects below the active hill boundary and actors.
Flush scenery at each outlined player. Draw projectile cores, foreground
weather and the remaining particles before sights, name tags and health. Reset the camera before HUD, notices
and menus. Apply the monitor shader once to the finished frame.

## MVP controls and screens

| Player | Movement | Throw | Build | Slide |
| --- | --- | --- | --- | --- |
| P1 | WASD | F | G | Left Shift |
| P2 | Arrow keys | K | L | Right Shift |

F/K throwing, health pips, scores, timer, respawn countdowns, protection outlines,
results, R rematch, and G/L building are implemented. Title, pause, results, and
F2 setup and Players support keyboard and controller navigation. Arrows or D-pad/left stick select, Enter/Cross/A confirms, Escape/Circle/B
goes back. Pad Start plays/resumes/rematches directly. Q returns to title from pause/results.
See [maps and settings](MAPS_AND_SETTINGS.md) for setup controls and persistence.
Show a player-colored placement outline when valid and a muted red outline when
blocked/on cooldown. The HUD shows build readiness/countdown, active wall count,
and brief success/rejection feedback. Walls have health pips and lifetime bars.
R also resets a running or paused match. A throw press is consumed once on the next
simulation tick; presses during pause, results, or release gating are discarded.
Pause/focus transitions clear pending throws and builds. Releasing movement, throw, build, slide, and Ctrl keys
is required after resume/reset to prevent held-key replay.

Compact player cards show slide readiness and cooldown. Dedicated feet-first side profiles for horizontal slides and overhead
poses for vertical and diagonal slides cover all eight projected travel directions,
independently of aim.
Native-resolution sprites, a short snow trail, blue glints, a low stretched sound,
and a SLIDING HUD label with remaining rapid shots mark the 1.2-second personal slow-motion slide. Slide
presses follow the same pause/focus/reset release gating as throws and builds.

Keyboard aim follows the last nonzero movement direction unless that player's
Ctrl key locks facing. F/K holds repeat at the normal cooldown by default;
F2 offers Press Only. Fresh presses can spend rapid shots, while held fire
never bypasses cooldown. Controller aim uses
an independent right stick that aims and shoots while deflected (see
[controller support](CONTROLLER_SUPPORT.md)). Left-stick speed is proportional.
Right-stick fire repeats at the normal cooldown and stops on centering, retaining
the last facing. F1 help explains stick movement and shooting. Throw-button throws
remain single presses, including rapid slide shots.
The title and controller diagnostics show assigned devices; F1 lists gameplay bindings. Disconnect
pauses play; Tab swaps assignments and pauses. Keep input neutral after resume.
For keyboard input, show a facing indicator for each
player. Start each life facing the arena center. The players share the keyboard
and screen; mouse aiming is not required. Build/slide and pad throw-button presses
are edge-triggered; held keyboard and right-stick fire use the normal cooldown.

- Main menu: play local, match setup, how to play, and quit; show assigned devices.
- Title opponent choice: Left/Right or P1 pad left stick/D-pad toggles Human and
  Computer for P2. Enter/Start/A starts with that choice. F2 also offers a saved
  slot configuration. In Computer mode the HUD labels the slot as CPU, shows its slide
  readiness.
- Local setup: show both control sets and player identities, then start the match.
- Playing: separate labeled health/score/cooldown displays and a shared match timer.
- Escape: pause all players; offer resume, restart, setup, help, pad swap, and title.
- Results: scores, winner/draw reason, rematch, replay, setup, help, and return to title.
- F1/help: paginated controls and combat, current bindings, and hazard exceptions.
- Show a release-controls prompt while start/resume is gated; simulation stays frozen.

Pause and clear pending actions on focus loss. Resume only through an explicit
menu action; no stale key presses may fire on return. Reset inputs when changing
screens. Do not include address entry or connecting screens until networking work.

## Controller check screen

F3 opens a two-player live controller check and pauses gameplay. Plot colored raw
stick positions and white post-deadzone output; show pressure bars, device/slot
names, and button/press counters. Raw readings must remain visible while gameplay
input is gated. F3/Escape returns to the originating menu or paused match; pad action/menu buttons in
the check screen must never resume, rematch, throw, or build. C clears counters.
Keep the same low-resolution bitmap style as the game.

## Accessibility and later work

Maintain readable HUD text at the initial 1280x720 reference resolution and when
resizing. Use consistent focus indicators and keyboard navigation in menus.
Controller support, keyboard/gameplay-pad rebinding, independent music/effects
volume and Standard/Large UI sizes are implemented; see [accessibility](ACCESSIBILITY.md). Keep input mapping separate from gameplay to support additional
devices later. Test simultaneous key combinations; keyboard ghosting may limit
some hardware, and the controls screen should explain the limitation.

Render the scene at 640x360 and enlarge with nearest-neighbor integer scaling.
Keep positions on internal pixel boundaries; use letterboxing for other window
sizes to avoid inconsistent pixel widths. Small windows below native resolution
may downscale with nearest-neighbor filtering. No antialiasing or smooth fonts.

## Implemented arcade polish

The title has a larger ice/chrome bitmap logo, slow sine-wave copper ribbons and
three depths of falling pixel snow. Nearer flakes land on the actual upper letter
silhouettes and gradually build uneven snow caps, bounded to keep the name readable.
Foreground snow stays clear of menu rows and instructions. This cosmetic animation
has its own seeded, fixed-step client state; it runs only on the focused title,
freezes in other screens, and resumes on return. F2 Animations Off shows a static
logo and ribbons with fixed caps and no falling snow. Both UI sizes use the same logo.

The full-width arena uses sparse falling snow, compact score cards, slide countdowns, a final-30-seconds timer accent,
and a results recap with award ribbons. Snow bursts mark hits, knockouts, slide starts,
building, bulb shattering and respawns; knockout labels distinguish eliminations.
Longer projectile trails retain the dark-outlined snowball head. The existing F2
effects toggle disables these ambient/burst/trail animations alongside combat
tweens. The camera stays fixed.

Player labels, local health pips and feet markers render after cover to preserve
identity when sprites are obscured. Reticles show aim at projectile height.
The eight-pose walk cycle advances with actual distance travelled and returns to
idle when blocked or stopped; analog speed naturally slows the gait. Essential contact notices
distinguish damage, snowman hits, slide blocks, spawn protection and both tree
reactions, persisting for 45 simulation ticks even with effects off. They freeze
on pause and reset on rematch. The slide countdown uses the selected Classic/Tactical cooldown.

Eight original synthesized cues distinguish throw, slide, hit, knockout, build,
bulb break, respawn, and match completion. M mutes/unmutes for the current session;
`--no-audio` runs without opening an audio device. A quiet footer label appears while sound is muted. Winter Bell Loop streams and loops on the title screen; Arcade Bell streams and loops during matches/results. Music pauses during gameplay pause, setup, controller diagnostics, and focus loss, resuming from its current position. Changing between title and gameplay restarts the selected track. M mutes music and effects together; F4 saves their independent volume levels.

Shooting lit bulbs causes a 0.8-second bowed, face-in-hands crouch with OOPS and
a recovery bar. Opponent snowballs pass overhead. Bumping lit bulbs keeps the
upright OUCH reaction and remains vulnerable to opponent fire.

Buildable cover uses staggered snow-block courses, a rounded snow cap, shaded ice
sides, and a player-coloured pennant. Two damage stages add cracks and chipped
snow. Three health pips and a lifetime bar sit below the silhouette; the HUD shows
active walls out of three. Walls last 20 seconds with a five-second build cooldown.

During that lifetime walls shrink toward the ground, drip, and spread meltwater.
After natural expiry the puddle remains for five seconds, shrinking away over its
last 1.5 seconds. Status pips/bars remain readable below the shrinking wall.
Water is drawn beneath placement outlines and actors. Effects-off removes drips
and ripples; pause and results freeze the presentation, and rematch clears it.

The board uses a low-contrast generated snowfield with wind-carved drifts and
ice flecks. Ice cover has layered
faces and reflections; trees and snowmen have additional material
shading and contact shadows. Walking adds tick-based bobbing, scarf movement and
boot spray, suppressed with Animations Off. These details are cosmetic.

Unlit trees show a small recharge bar and relight after 10 simulation seconds.
F11 toggles fullscreen from gameplay, setup, or controller diagnostics. Switching
pauses the match and clears pending input. Window size/position are restored on
return; applying pixel scale in fullscreen sets the size used on return.

## Weather presentation

A single footer line below the arena shows current weather, rain/snow modifiers
and the final three-second forecast. Blizzards show the compass heading of the
world wind's push direction. Both UI sizes retain the full arena. Essential hit
and aim-lock notices appear below the top HUD, clear of the weather strip.
Rain uses layered streaks, landing splashes, roof/branch drips and persistent wet
reflections. Snow gradually builds uneven caps on branches, hats, cover roofs and
temporary walls, with ground drifts and blue-shadowed flakes. Rain melts those
coatings over time; hit trees shed current powder and can become snowy again.
Blizzards add denser wind trails, gust ribbons and cool haze. Precipitation blends
between conditions; integrated cosmetic wind keeps particles continuous across
gust changes. Animations Off suppresses precipitation, drips and ripples while
retaining coatings, ground cues and the weather HUD. Animation follows ticks and
freezes during pause/results, with no camera shake or flashes. See [weather](WEATHER.md).

## Christmas demoscene HUD

Three to five riveted copper scoreboard panels use dark scanline faces, copper trim,
candy-cane side rails, holly and a thin pine/light garland. Player names and slot labels use their chosen identity colours. Scores have recessed two-digit chrome displays;
the shared chrome timer turns amber in the final 30 seconds. Three
filled/hollow baubles per player indicate health without relying on colour alone.

Last Snowman Standing replaces the scoreboard's point value and baubles with
remaining lives, with health still indicated on player markers. Players waiting
to respawn show a countdown, and players at zero lives show ELIMINATED.
The life baubles remain readable with Animations Off. Score popups apply to
the score modes.

Capture the Flag labels both bases and flags with A or B. Markers and the
countdown show team membership independently of outfit colour. The timer
strip lists team scores and HOME, the carrier slot or seconds until return.
Match point underlines the whole team. CAP on the recap counts individual
captures and the heading shows both team totals.

Match point marks slots one elimination from the target in Free for All, or
one capture point away in King of the Hill. In survival it marks a slot when
only one rival has lives left, and that rival has one life and one HP
without a Frost Shield.
A gold underline identifies eligible slots and the timer panel names the cue.
The indicator works with Animations Off. Transient hit, build, power and capture
text clears when pause, results, or a nested match menu is visible.

Duel panels are 45 pixels tall in both UI sizes; Large doubles status lettering
inside the same 56-pixel header. The slide and wall readouts align with their
meters. The fraction beside the bricks counts active walls out of three.
Each ability displays OK when ready or its remaining seconds rounded up with
an S suffix. SLIDING shows one snowball pip per rapid shot allowed. A bright
pip is available and a hollow pip is spent. Segmented player-coloured and
gold meters show slide and build recharge; they dim during death/stun. Respawn,
stun and active slides temporarily replace the ability line. Build feedback, hit
notices and aim lock appear in dark badges below the appropriate panel.

A copper-edged weather rail fills the existing 24-pixel footer, with a weather
icon, modifiers and forecast. Standard also shows help/menu shortcuts and mute;
the P1 slot label includes MUTE in both sizes. Large keeps
the weather text centred and doubled. F1/help and Escape/pause provide details.
Copper glints and garland lighting follow match ticks, freeze on pause/results
and become static with Animations Off. Decorative geometry stays outside the
full 640x280 arena; only essential notice badges overlay its top edge.

## Translucent Christmas menu windows

Title, pause, results, setup, accessibility, bindings, help, controller diagnostics
and release prompts share a dark glass window style. The body is 90 percent
opaque. A restrained full-screen dimmer leaves about 7 percent of the backdrop
visible through pause and settings windows. Shadows occupy only the edges so
they do not accidentally make the glass opaque. Copper/candy-cane borders, snow
caps, holly, chrome headings and gold focus brackets match the scoreboard.

Menus opened from a match show its frozen arena behind the glass. Nested windows
from results suppress the results card in the underlay to avoid stacked menus.
Title-side menus use the frozen winter backdrop. The visible panel has a snowflake cursor
and a slow selection sweep. Changing menus slides the previous panel out
and the new panel in over 150 ms. Returning to gameplay clears panels
immediately. Unfocused and nested menu clocks freeze. Animations Off makes
transitions immediate and keeps the selected row clearly marked.
F2 and Players show mode, arena schematic, weather and active slot inputs
alongside the text. Custom maps use a generic schematic.

Trees use five asymmetric branch whorls, drooping needle tips, shaded bark and
broken snow pillows. Tree hits
shed their current snow from all five layers and leave clumps around the trunk;
rain melts these piles and snowfall can recoat the branches. Later hits shed
regrown powder in independent 24-tick showers; bare hits do not restart old falls
or remove existing piles. Snowmen
use three shaded snowballs, twig arms, charcoal felt hats, striped red scarves
and small coal features. The raised-arm windup, target cross, bulb lights and
recharge feedback remain visible. All geometry is native pixel art; collision
footprints, depth ordering and simulation behavior are unchanged.

## Expanded board framing

The snowfield fills a 640x280 pixel rectangle at (0,56). Its northern 36 pixels
provide headroom for taller actors; the complete 24x24 ground plane maps to
640x244 pixels at (0,92). A character standing against the north boundary keeps
its full hat below the scoreboard. Labels move to the side near that boundary.
A snowy fence with lanterns and distant pines occupies only the headroom,
behind players and labels. Navy shadows soften the other edges. The top scoreboard and bottom weather/help footer
remain outside the ground surface. Camera scales and controller screen-to-world
projection share constants in `InputProjection.hpp`; world size, collision and
simulation speeds are unchanged. Weather covers the expanded surface, and player
labels clamp to the new screen edges.

## Larger winter characters

Standing characters use 28x36 native pixel cells inspired by the original simple
silhouettes. Oversized heads, floppy bobble hats, stubby boots, squat coats and
large white mittens give them playful proportions. Blue has a toothy grin and
orange a crooked smirk, with rosy cheeks and opposite cap slouches.
Strides alternate lifted boots, counter-swinging mittens, a one-pixel body bob,
scarf flutter and a delayed pompom wobble. Idle coats puff and eyes occasionally
blink; all motion follows match ticks.
Three accepted-shot follow-through poses keep each walk frame's legs, with no
change to shot timing. Dedicated crouch/bump poses retain the same rounded style.

The 48x48 slide cells depict a football tackle: one extended leading leg, one
folded trailing knee, a leaning torso, a braced rear hand and a balancing arm.
Six poses enter, glide and recover in all eight travel directions. Entry follows
the accepted slide's elapsed ticks; recovery follows its remaining ticks, including
Rain/Snow duration changes. The middle two poses alternate during the glide.
Repeated/cooldown-rejected presses never restart the sequence; aim remains independent.

Labels/health bars and protection brackets clear the taller silhouettes. Reticles
use a consistent projected distance to clear hats and labels, at projectile height.
Animations Off retains static slide/reaction cues but removes optional gait,
idle, throwing and slide motion. Pause/results freeze all character motion;
rematch clears it. Human two-player readability and animation-feel testing remains pending.

## Player and object readability

The cap slouch and single or double pompom distinguish slots alongside outlined
cross, diamond, square and triangle sights and one to four inset badge bars.
The same shapes remain with Animations Off. Standing idle breath, throws,
slide poses, knockout cushion and victory arms reuse existing animation clocks.

Gifts have a gold bow. Red wrapping hints at Giant Snowball, violet at Triple
Shot, blue at Frost Shield and green at Quick Build. The hint is optional and
the pickup notice identifies the power. The hill border has four gold markers
and a dashed preview. Three pine variants retain five snow-bearing tiers.
Snowmen narrow their eyes and raise an arm during the existing windup.
An observed new wall rises through dust in three stages over eight ticks. The rise scales only
the raised profile, leaving the full footprint and mass meter intact. Animations Off shows the full height immediately. Health cracks,
rain-darkened bases and actual remaining mass are visible in both settings.

## Crystal combat effects

The client batches native-pixel effects in `ArcadeEffects`. Snowballs stretch
along the throw direction for two ticks and leave short dithered trails. Giant
shots leave heavier ten-tick trails against seven ticks for normal shots. Blizzard wind carries the powder. Impacts throw
flakes that settle, and damage turns only the victim's silhouette white for
one tick before the usual tint fades. Knockouts add spinning stars and a
radial burst with a hollow shock wave. A five-tick scale accent stays anchored
at the boots. The KO badge shares a plate with the respawn timer. Slides spray snow, new walls rise through dust, damaged walls
emit rings and destroyed walls scatter ice. Natural melts stay quiet.

Gifts sparkle and release a ring of stars and confetti on collection. Giant, triple, shield and
quick build use frosty glows, three orbiting flakes, hexagonal shells and
rising sparks respectively. Hill energy follows the capturer's colour,
crackles on contests and sends out a 16-tick pulse per point. Scoring adds gold panel sparks
and a larger +1 badge. Match-point players shimmer gold.

All effects use observed match ticks. Pause and results freeze them.
Animations Off keeps projectiles, objective outlines, power markers and HUD
cues while suppressing optional motion and flashes. F4 Screen Shake controls
a four-tick, two-pixel maximum arena jolt on knockouts and wall shatters.
HUD and menus stay fixed. There are no full-screen flashes.

## Decorated cover

The native `snowfort-courtyard` map selects a client-only winter-diorama treatment:
a cooler snowfield tint, stepped blue cover shadows, cream footing drifts and
small amber light pools. Ice roofs have broken diagonal facets; front faces have
deeper blue bases, evergreen scallops, coloured lamps and red end ribbons. Lamps
have a subtle one-pixel highlight driven by match ticks, held static with
Animations Off. Weather coatings and melting still render over the decorated ice.

Decoration stays attached to existing cover. Arena geometry, spawns, collision,
weather rules and projection are unchanged. The remaining built-in maps now use related presentation palettes; custom maps
use neutral lighting and undecorated cover. Physical
controller and two-person readability/feel checks remain outstanding.

## Character action polish

Accepted throws now use a more articulated mitten follow-through and delayed
pompom sway while retaining walking legs. Slide entry/recovery tuck the leading
boot in profiles and overhead poses (including baked diagonal directions).
Knockouts use four native 28x36 atlas poses: collapse, airborne cap, falling cap,
and a settled snow cushion. Their age derives from the existing respawn deadline;
the client samples poses at two-thirds speed so they settle after 27 ticks and never delay respawning. Names prefer a spot above the player and respawn timers below.
Living names get first choice. The renderer offsets or stacks tags, excluding
previously occupied rectangles and favouring space clear of actors, reticles,
the active hill and HUD notices. A fallen sprite yields to a nearby survivor. Animations Off immediately displays
the final pose; pause/results retain the current pose. No combat timings change.

## Match introduction and podium

New matches, restarts/rematches and applied match setups begin with a three-second
client presentation: profile-coloured portraits, local names and a large 3/2/1 count.
GO occupies the final 300 ms of the same three seconds. Animations Off skips the stamp bounce.
World, AI, combat timers and weather do not step during this introduction. It starts
after the existing neutral-input gate, pauses in menus/on focus loss and resumes
from its remaining time. Countdown clicks are discarded; on completion the normal
neutral gate prevents carried input from becoming an accidental first action.
The count remains visible with Animations Off because it communicates match start.

Accepted scoring briefly shows a player-coloured +1 badge when animations are on.
Results show an animated winner portrait and a row card for each active slot, with award ribbons below. Both
UI sizes show scores (lives in Last Snowman Standing), hits/throws, accuracy,
knockouts dealt/taken, walls, slide dodges, gifts and mode-specific time on one
screen. Measure each column across all active rows and its header, including
the slot prefix and up to ten name characters. Use one font size throughout
the table. Large uses tighter letter spacing for multi-digit counts and can
fall back to Standard for the whole table if unusually long totals require it.
Accuracy uses projectiles launched, so Triple Shot can land several
hits from one throw. Awards follow a fixed category order and skip tied top
values. Sharpshooter requires five throws. The end reason sits above the table,
and the weather footer is hidden during results. All six menu actions remain available through keyboard and pad
navigation with Rematch selected first. The four-pose raised-mitten triumph
uses a client clock that freezes in nested menus/on focus loss and is static
with Animations Off. The frozen arena does not step.

## Title and map lighting

Title scenery adds dithered green/violet aurora curtains, a shaded pixel moon, three
rolling snow/forest layers with slow parallax and a copper footrail. The ice logo has bevels,
snow caps, gold glints and a shine sweep. PRESS START blinks beside the
immediately usable menu without adding a screen. F5 opens Players. The title clock drives all motion;
Animations Off uses a fixed scene and nested menus retain the frozen backdrop.

Map styles are selected only for known built-in IDs: Courtyard uses blue ice and
amber, Split Ridge blue-violet snow and gold, Polar Loop turquoise snow/lighting,
Frosty Clearing warm cream, and Crossroads lavender. Existing props receive small
wind-packed snow footings. Cover maps share decorated ice and themed trim; open
maps gain no cover or collision. Ground lighting adds dawn in Clearing,
golden afternoon at Crossroads, blue hour in Courtyard, twilight on the Ridge
and aurora reflections on Polar Loop. Custom maps use daylight. The title
shares the lit fence and ordered dithering around the moon.

Packed paths and ice are cosmetic. Shadows sit below actors and objectives.
Tree sway, lamp glints and ice sheen use match ticks and stop with Animations
Off. A one-pixel rim separates players from textured snow. Human readability
checks with two to four players remain pending.

## Local player profiles

Choose Players on the title, the last F2 setup row, or press F5. Up/Down selects a field.
On Player, Left/Right switches among all four slot pages. Name accepts
keyboard text via Enter and cycles presets with Left/Right or the D-pad.
Color cycles through available swatches. The outlined swatch is selected,
and a crossed swatch belongs to another slot. Hat selects a classic cap,
scarf-coloured stripe or contrasting pompom and cuff. The preview alternates
standing and walking on a menu clock. Animations Off holds the idle portrait.

Both UI sizes show one player per page. Save Players or pad Start commits all four
profiles. Escape/B discards the page draft. From F2, saving returns to setup,
where Escape/B returns to pause and Resume passes through the usual release gate.
Names appear above players, on the HUD, in hit notices, and in the countdown and
results. P1 keeps a cross reticle and one marker bar, P2 a diamond and two bars.
Face, cap lean, slot number and filled/hollow health shapes also identify players.
Two-person readability on a moving, snowy board remains pending.

## Objective feedback

F2 opens on Mode. Selecting King of the Hill explains the scoring rate.
The title and countdown identify the mode. In two-player Large UI the +1
badge moves below the relocation countdown while the preview is active.

The active hill uses a solid frosted ring with an accent for the capturing slot
or a contested colour. A text badge gives the same state. Capture meters fill
over 30 accumulated sole-occupancy ticks per point, and the timer shows the
resolved FIRST TO target. F2 updates the target when mode, preset or player
count changes. For two, three and four players the Quick targets are 30, 20
and 15 and the Standard targets are 60, 40 and 30. Match point is one below
the active target, including custom limits. Results repeat the target above
the table. The recap HILL column shows total sole-occupancy seconds. The dashed preview ring and countdown appear two seconds before a
relocation. Gifts use a ribbon silhouette and a temporary NEW label. Each power
shows a letter badge at the player and a named HUD badge with seconds and
remaining throws where applicable. Combat notices identify powered hits and
Frost Shield blocks. Results identify capture points or eliminations. These cues
remain visible with Animations Off. F1 explains the rules at both UI sizes.


## Three and four local slots

For Capture the Flag, Left/Right on Player Count cycles between two and four
on keyboard and controller. Selecting the mode with three active slots adds
a CPU in P4 and shows “CAPTURE THE FLAG NEEDS 2 OR 4 PLAYERS” until the next
selection or edit. Practice cycles between one and three bots. Both UI sizes
show adjacent P1 and P2 recap rows in duels. See the [setup, Practice and
recap captures](../screenshots/ctf-teams/).

F2 groups the player count and active slot choices together. Unassigned controller
slots show a Start-to-join cue. The Players editor covers P1 through P4 on separate
pages. P1 uses a cross, P2 a diamond, P3 a square, and P4 a triangle. Slot labels
and marker counts identify players without color.

Three and four players use compact scoreboard panels within the existing HUD
rail at both UI sizes. Score, health, wall status, capture progress, power and
hit notices follow each slot. A contested hill turns red regardless of which
slots occupy it. The countdown shows all portraits and the recap stays in slot
order. Compact Large replaces the word SLIDE with a skate and stacks the
active count under the bricks to leave room for both doubled timers. The two
segmented meters remain visible during hill capture. Portrait chips use the
profile’s idle sprite. Short bauble cracks and gold score changes use existing
damage and score feedback. Match point adds crowns beside the timer. The arena uses the same full
shared projection. Human readability and controller validation remain pending.


## Title exhibition

Two profile sprites exchange a volley over the title. F6, `--demo`, or 20 idle
seconds on the animated title starts an isolated match using the selected arena,
mode, player count and present rules. Two to four CPUs play for up to 30 seconds.
Capture the Flag uses two or four CPUs and a one-capture target. Other score
modes target five points. Snow, blizzard and rain rotate. A copper
scroller replaces the weather footer and results hold for three seconds.
Enter/A or Start begins a fresh local match using the saved settings. Escape/B
dismisses the exhibition. Animations Off disables autoplay, the title volley,
and scrolling. Explicit exhibitions still run. Focus loss suspends play.

## Cabinet display

PostProcess presents the completed native frame to the window or screenshot.
[Display style](ACCESSIBILITY.md#display-style) controls this single pass.
Match point uses the HUD's mask to add a warm edge pulse every three seconds
of match ticks in Arcade and CRT. No camera movement or gameplay clock changes
are involved. A 360 ms scanline roll introduces the title. A dithered iris
opens over the first countdown and results frames, independently of controls
and release gating. These reveals advance on focused client time only while
their destination screen is visible. Animations Off cuts immediately.

## Instant replay

A local score-limit finish (knockout, hill point or flag capture) or final
survival elimination, including simultaneous eliminations, plays the last
four seconds once at half speed. Enter, Escape, Space or any assigned pad's
Start, A or B skips to results. Automatic playback resumes on focus return.
Timeouts, training, Animations Off and F4 Auto Replay Off bypass this clip.

New trophies appear on Results after the highlight finishes or is skipped.
Neither replay path records career progress. Both use the equipped coats,
caps and projectile trails. Winners show their podium decorations
on the held final score strip and on Results.
Rematch remains selected on results. Move down once to Replay and confirm
with Enter or A/Cross. The last ten seconds show compact scores (lives in
survival and team totals in CTF), a progress bar and a gentle zoom toward the final action. The last
1.5 seconds run at half speed unless overridden. Animations Off keeps normal
speed, disables speed changes and holds the camera steady.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Pause or resume | Space | A/Cross |
| Restart clip | Left or R | Left |
| Toggle normal/half speed | Right | Right |
| Return to results | Escape or Enter | B/Circle or Start/Options |

Focus loss and controller disconnect pause playback. The clip ends on a short
hold of the deciding tick, then returns to results with Rematch selected.
