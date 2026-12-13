# Snowstorm PvP preproduction checklist

This Linux build is for local testing. Keep the archive private. Music redistribution
rights are unresolved. See QUICKSTART.txt for runtime requirements and controls.

## Start a session

From the extracted folder, run `bin/snowstorm-pvp --settings "$PWD/playtest.json"`.
Use a writable directory. This keeps F2, F4 and F5 saves separate from everyday
settings. Use a new filename to start from defaults. Press F2, change Mode with
Left/Right and press Enter to play. Release controls during the countdown.

Record the archive SHA-256, date, Linux version, display, input devices and
connection types. For each match, record mode, map, weather, players or AI
difficulty, slide setting, duration, result, and anything confusing or unfair.

## Build checks

Running `tools/playtest.sh build` from the source tree produces a fresh local
folder. Review checks.log and the four HUD screenshots alongside the archive.

- [ ] Release build and all CTest cases passed.
- [ ] Extracted launcher starts outside the install folder. All bundled maps
      validate. All four modes save settings and render a frame.
- [ ] Verify the archive with `sha256sum -c SHA256SUMS` before reuse.

## Human checks

- [ ] Play Free for All on Quick. Verify score, match point, respawn shield and results.
- [ ] Press F2 and select King of the Hill on the first row. Enter the ring
      alone, contest it, then separate. Verify one point per second of sole
      control, preserved progress and no knockout points. Check the two-second
      preview and 15-second move, then verify the recap and a fresh rematch.
- [ ] Play Capture the Flag in 1v1 and 2v2. Steal both flags and verify that
      neither carrier scores. Knock out a carrier, return the flag by touch,
      then repeat and wait ten seconds. Check the carrier labels, team totals,
      personal captures and rematch reset. Switch from three players to CTF.
      Verify P4 becomes a CPU and Player Count skips three in both directions.
- [ ] Play Last Snowman Standing on an open map and a cover map. Swap sides.
      Verify that each knockout costs one life, respawns stop at zero lives
      and Rematch restores all three lives.
- [ ] Try Easy, Normal and Hard. Compare Classic and Tactical slides, fixed and
      dynamic weather, wall placement and flanking on the three cover maps.
- [ ] Check shared-keyboard rollover with simultaneous movement and actions.
      Test PS4, PS5 and Xbox pads over USB and Bluetooth, including reconnect,
      menus, stick aim, triggers and neutral gating.
- [ ] Pause, lose focus, resume and rematch. Check both UI sizes, Animations
      Off, outfit contrast, HUD readability, sound mix, mute and saved bindings.

## Decision

Log failures with reproduction steps, expected and actual outcome, frequency
and a screenshot if useful. Mark untested hardware explicitly. Hold wider testing
for crashes, lost settings, stuck input, wrong winners or unreadable essential
cues. Retest fixes on the affected configuration. Record the reviewer, date,
open issues and decision to continue or hold. Public distribution requires a
separate music rights decision.
