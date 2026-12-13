# Local playtest session

Plan 35–45 minutes for two to four people on one shared display. Pick one
person to record observations and keep input assignments, build version and
display distance in the session notes. With three or four people, use pads for
the extra slots and join with Start/Options. Use F3 to verify assignments and
F2 to select the player count. If fewer devices are available, use two humans
and fill additional slots with Normal AI. Record which slots were automated.

## Rotation

| Round | Mode | Arena | Preset | What to compare |
| --- | --- | --- | --- | --- |
| Practice | Free for All | Frosty Clearing | Quick | Movement, aim, throwing, builds and slides. Pause, hold a gameplay control, and check the release prompt on resume. |
| 1–2 | Free for All | Snowfort Courtyard | Quick | Swap starting slots between matches. Note first contact, blocked spawns, escape routes and whether a respawn offers a fair chance to recover. |
| 3–4 | King of the Hill | Split Ridge | Quick | Play once with presents off and once with them on. Note time to contest, stalled points, and whether a power made a fight feel decided on pickup. |
| 5 | King of the Hill | Polar Loop | Standard | Check moving hill routes and whether players can recover a lead. Ask whether contesting should drain a leader's banked capture time. Currently it pauses progress and preserves the bank. |
| 6–7 | Last Snowman Standing | Frosty Crossroads | Quick, then Standard | Note time to first life lost and first elimination, eliminated players' wait, whether hiding beats engaging, and how timeout by lives and knockouts feels. |
| 8–9 | Capture the Flag | Frosty Crossroads | Quick | Try 1v1 and 2v2. Swap sides and check who has each flag, whether the home condition is clear and how often the defenders can recover a drop. |

Use Classic slides and Dynamic weather for the rotation. If time permits,
replay the same Quick Free for All pairing with Tactical slides, reverse the
slide order in the next session and compare survival, recovery and rapid fire.

## Readability and controls

- Switch between Standard and Large via F4. From the expected viewing distance,
  read the HUD, reticles, health markers, mode alerts and results stats for all
  active slots. Confirm Rematch has focus and test Up/Down plus Enter/A.
- Ask participants with colour-vision differences which players or effects they
  confuse. Try identifying players by slot, reticle shape and marker count
  across overlapping outfits, bright snow and cover. Record the specific pair
  of palettes and weather. Try Animations Off and repeat the results check.
- Join and rejoin pads in supported menus, including after disconnect. Check
  that only the expected slot responds and that menu inputs cannot leak into
  play after changing settings. Use the [physical controller checklist](CONTROLLER_PLAYTEST.md)
  for per-device controls and hotplug details.
- In KotH, identify hill move warnings and distinguish sole capture from
  contesting. With gifts enabled, list which of Giant Snowball, Triple Shot,
  Frost Shield and Quick Build changed the outcome, and why.

## Feedback form

- Build, player count, keyboard/pad models, display, UI size and animations.
- Round, mode, map, preset, presents and initial slots. Which player slots
  experienced each issue? Include elapsed time or the nearest score change.
- What felt fair or unfair about your starting route and respawns? What prompted
  or discouraged a rematch?
- How did contesting feel? Should contesting drain banked progress? Which power
  changed your choices? How long did you wait after elimination?
- Which text, player markers, colours or controller assignments were hard to
  distinguish? What did you expect to see or happen instead?

## Collecting evidence

Enable **Local Match Log** in F4 with Left/Right and save, or launch
`snowstorm_client --match-log` for one run. Logging is off by default. Local
finished matches append one JSON object per line to `matches.jsonl` next to
`settings.json` (normally `~/.config/snowstorm-pvp/`, respecting
`XDG_CONFIG_HOME` and `--settings`). Title exhibitions have separate worlds
and are excluded. Write failures leave play running. The CLI flag does not
persist. The log stores slot numbers and gameplay metadata and omits profile
names, device names and identifiers. The input field describes the configured
keyboard and pad availability at match end.

Inspect the log with a text editor, or use `jq -s . path/to/matches.jsonl` to
view it as an array. Duration, capture and survival counters use ticks.
Divide by the record's `ticks_per_second` for seconds. Accuracy is damage
contacts per player projectile launched. The log also counts accepted throw
actions separately because Triple Shot launches three projectiles.

Attach the matching JSON lines, the feedback form and the
[AI sweep summary](BALANCE_SWEEP.md). Include screenshots for readability or
join issues. Record the build and actual settings for any replayed comparison.
AI results help choose cases to replay with people. They do not replace human
observations.

Xvfb reference captures from live bot matches cover both UI sizes. Compare
[2 players Standard](../screenshots/recap-2-player-standard.png),
[2 players Large](../screenshots/recap-2-player-large.png),
[4 players Standard](../screenshots/recap-4-player-standard.png) and
[4 players Large](../screenshots/recap-4-player-large.png), plus
[4-player Last Snowman lives](../screenshots/last-snowman-lives-four-player.png).
