# Original pixel art

Rebuild with `python3 tools/generate_pixel_assets.py` from the repository root.
The standard-library-only generator uses the editable pixel patterns and palettes
in `tools/player_sprite_art.py`; the legacy pine pattern stays in the entry script.
PNG output is deterministic; no image-generation service or external art is used.

- `players.png`: 112x3384 RGBA atlas. Each cell is **28x36 native pixels**, with a
  feet anchor at (14,35). Columns are front, back, right, and left. Each player
  has 47 rows: blue first, then orange. Rows within each player are eight walk
  poses (0–7), idle/breathe/blink (8–10), three throw follow-throughs combined
  with all eight leg poses (11–34), shallow/mid/deep crouches (35–37), and an
  upright face-covering reaction (38), and collapse/cap-bounce/settle knockout poses
  (39–42), followed by four raised-mitten victory poses (43–46). Metadata lives in `client/PlayerSprite.hpp`.
- `players_slide.png`: 384x576 RGBA atlas with **48x48** cells. Columns are down/up
  overhead poses, right/left side profiles, then down-right, down-left, up-left,
  and up-right diagonal poses. Rows are six blue animation poses, then six
  orange poses. Horizontal profiles anchor at (24,39); other poses at (24,24). These
  feet-first slide poses use native pixels and follow projected slide direction,
  independently of aiming.
- Oversized heads, floppy bobble hats, squat coats, stubby boots and large white
  mittens bring back the original simple silhouette with playful proportions.
  Blue grins, orange smirks, and both have rosy cheeks; their cap slouches oppose
  each other. The eight walk poses waddle, with lifted boots, mitten swings, scarf
  flutter and delayed pompom wobble. Idle coats puff and eyes blink.
  Slides use one extended lead leg, a folded trailing knee, a leaning torso and
  a bracing hand. Rows 0–1 enter the slide, 2–3 glide, and 4–5 recover. Animation
  follows the accepted slide's elapsed/remaining ticks, including weather duration;
  Animations Off holds the settled glide pose. All eight travel directions share
  this sequence independently of aim. Throws retain the eight moving leg poses.
- `pine.png`: legacy 20x32 RGBA sprite, retained for reference. Current trees
  use layered branch geometry in `client/SceneRenderer.cpp`.
- The 5x7 bitmap alphabet, ice cover, snow details and HUD are
  authored in `client/SceneRenderer.cpp`.

Render at 640x360, without smoothing. Sprite placement snaps to whole internal
pixels. Use integer upscaling and letterboxing to avoid uneven pixels. Windows
smaller than the internal resolution use nearest-neighbor downscaling as a fallback.

Throw follow-throughs now articulate the throwing mitten separately from the ready
arm and add a delayed pompom sway. Slide entry/recovery tuck the leading boot in
both profile and overhead poses. Knockouts collapse for four ticks, then bounce
and settle the cap over a snow cushion; the final pose holds from tick 18 until
authoritative respawn. Animations Off shows the settled knockout immediately.

Victory poses run on the results screen presentation clock; the frozen arena and
match state do not advance. Animations Off selects a static raised-arm pose.

Local profiles remap the seven coat/scarf palette keys for the selected slot in
both atlases. The generator marks the pompom/cuff and two stripe rows with
near-identical RGB keys before mirroring or baking diagonals. Classic restores
the original shades. Stripe recolours the two rows, and Contrast recolours the
pompom and cuff. Outlines, skin, mittens and foot anchors keep their authored
pixels. The client caches texture variants by atlas, slot, palette and hat.

The main pompom leans left for P1/P3 and right for P2/P4 in standing poses.
P3/P4 also show a smaller second pompom. The raw PNG carries all pompom
keys, so inspect the [rendered sheets](../../screenshots/gfx/sprites/) for the
in-game silhouettes. The idle breathe row includes a small puff. Each coat
gets a final pixel bevel after mirroring or baking its travel direction.
