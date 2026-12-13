# AI balance sweep

## Village, harbor and yard — 5,760 matches

The Release run used GNU C++ 15.2 on Linux, seeds 100–109, Dynamic weather
and Classic slides. Each of the 576 cells has all ten seeds. Each summary row
pools 160 games across Easy, Normal, Hard and Mixed, presents off/on and
Quick/Standard. To reproduce it, run the following for each new map ID.

```sh
build-r/snowstorm_sweep data /tmp/village.csv /tmp/village.md 10 100 --all candy-cane-village
build-r/snowstorm_sweep data /tmp/harbor.csv /tmp/harbor.md 10 100 --all frozen-harbor
build-r/snowstorm_sweep data /tmp/yard.csv /tmp/yard.md 10 100 --all workshop-yard
```

The measured runs used parallel seed ranges 100–102, 103–105 and 106–109.
Each starts at the same phase of the three-match Mixed rotation. The last
Village shard stopped partway through CTF. Its complete FFA, KotH and LSS
rows were kept and the entire four-seed CTF subset rerun with `--ctf`.

### Findings and follow-up

- In the first Village layout, 14 of 20 Normal FFA duels without presents
  reached time, four with at most one total knockout. Opening diagonal routes
  through eight cottages reduced those counts to eight and zero. The first
  Workshop crate corners blocked CPU approaches to the hill. Shorter belts
  and offset crates let all three levels win against idle P1 in all four modes.
  Only final layouts appear below.
- Workshop four-player CTF favors B (120/160), especially Easy (39/40).
  Normal was close (19 B, 20 A, one draw). Harbor CTF duels favor B (106/160),
  including 34/40 Hard games. Village 2v2 was close (77 A, 78 B, five draws).
  Team A swept all 480 three-player CTF games with two bots against one.
- Harbor three-player FFA favors P2 (81/160). In LSS, P1 won 82/160 with
  three and 65/160 with four. Four-player Workshop LSS gave P1 just 18 wins.
  Two-player FFA hit time in 40% of Village and Harbor games and 50% in
  Workshop. Prioritize those duels and both CTF sides in human testing.
- Rotating each layout 180 degrees exchanges both pairs of team spawns.
  No disconnected routes were found. Slot, spawn and bot behavior are
  confounded here. These results flag playtest risks without establishing
  geometry as the cause. Combat and AI were unchanged.

### Counts by mode and roster

Wins follow P1 through P4, or A / B in CTF. Draw and timeout counts can
overlap. Gap counts games with at least 60 seconds between scores, disabled
for LSS. Durations use median and nearest-rank P90. Flags count cells out
of 16 with a share outside 35–65% in duels or CTF, or above 1.5 times an
equal share otherwise. Draws stay in the denominator. Small ten-game cells
are noisy. See [all 576 cells](ARENA_SWEEP_CELLS.md).

| Map | Mode | Players | Wins | Draw | Timeout | Gap | Median / P90 s | Flags |
|---|---|---:|---|---:|---:|---:|---|---:|
| candy-cane-village | FFA | 2 | 74 / 68 | 18 | 64 | 46 | 180.0 / 300.0 | 9 |
| candy-cane-village | FFA | 3 | 44 / 66 / 48 | 2 | 7 | 4 | 132.8 / 252.2 | 4 |
| candy-cane-village | FFA | 4 | 33 / 57 / 42 / 28 | 0 | 0 | 1 | 104.3 / 206.3 | 15 |
| candy-cane-village | KotH | 2 | 67 / 93 | 0 | 0 | 0 | 113.2 / 186.5 | 7 |
| candy-cane-village | KotH | 3 | 48 / 65 / 47 | 0 | 0 | 0 | 105.6 / 188.2 | 4 |
| candy-cane-village | KotH | 4 | 37 / 58 / 33 / 32 | 0 | 0 | 0 | 100.0 / 183.8 | 11 |
| candy-cane-village | LSS | 2 | 82 / 78 | 0 | 15 | 0 | 75.7 / 161.8 | 8 |
| candy-cane-village | LSS | 3 | 46 / 60 / 54 | 0 | 3 | 0 | 83.5 / 123.7 | 2 |
| candy-cane-village | LSS | 4 | 38 / 56 / 22 / 42 | 2 | 8 | 0 | 82.5 / 141.1 | 16 |
| candy-cane-village | CTF | 2 | 73 / 84 | 3 | 6 | 61 | 106.5 / 193.3 | 10 |
| candy-cane-village | CTF | 3 | 160 / 0 | 0 | 0 | 12 | 50.8 / 87.7 | 16 |
| candy-cane-village | CTF | 4 | 77 / 78 | 5 | 7 | 55 | 108.8 / 194.5 | 3 |
| frozen-harbor | FFA | 2 | 59 / 91 | 10 | 64 | 45 | 180.0 / 300.0 | 12 |
| frozen-harbor | FFA | 3 | 45 / 81 / 34 | 0 | 2 | 1 | 122.0 / 230.4 | 5 |
| frozen-harbor | FFA | 4 | 52 / 53 / 27 / 28 | 0 | 0 | 0 | 97.1 / 185.2 | 14 |
| frozen-harbor | KotH | 2 | 65 / 95 | 0 | 6 | 6 | 118.4 / 234.8 | 4 |
| frozen-harbor | KotH | 3 | 50 / 60 / 50 | 0 | 0 | 0 | 130.6 / 244.9 | 2 |
| frozen-harbor | KotH | 4 | 49 / 38 / 50 / 23 | 0 | 1 | 0 | 136.0 / 244.2 | 11 |
| frozen-harbor | LSS | 2 | 56 / 102 | 2 | 2 | 0 | 69.5 / 135.7 | 12 |
| frozen-harbor | LSS | 3 | 82 / 48 / 30 | 0 | 2 | 0 | 76.0 / 118.3 | 12 |
| frozen-harbor | LSS | 4 | 65 / 48 / 18 / 29 | 0 | 7 | 0 | 77.8 / 132.9 | 16 |
| frozen-harbor | CTF | 2 | 53 / 106 | 1 | 2 | 31 | 92.7 / 156.1 | 8 |
| frozen-harbor | CTF | 3 | 160 / 0 | 0 | 0 | 4 | 44.4 / 72.3 | 16 |
| frozen-harbor | CTF | 4 | 73 / 85 | 2 | 6 | 63 | 118.2 / 197.2 | 11 |
| workshop-yard | FFA | 2 | 72 / 76 | 12 | 80 | 41 | 180.0 / 300.0 | 9 |
| workshop-yard | FFA | 3 | 40 / 75 / 42 | 3 | 3 | 0 | 130.3 / 241.7 | 7 |
| workshop-yard | FFA | 4 | 41 / 28 / 49 / 40 | 2 | 4 | 0 | 133.5 / 240.0 | 10 |
| workshop-yard | KotH | 2 | 79 / 81 | 0 | 5 | 4 | 112.1 / 192.8 | 6 |
| workshop-yard | KotH | 3 | 64 / 40 / 56 | 0 | 0 | 0 | 116.3 / 191.7 | 7 |
| workshop-yard | KotH | 4 | 35 / 50 / 38 / 37 | 0 | 0 | 0 | 109.7 / 199.4 | 13 |
| workshop-yard | LSS | 2 | 76 / 82 | 2 | 4 | 0 | 84.9 / 153.6 | 10 |
| workshop-yard | LSS | 3 | 50 / 78 / 32 | 0 | 5 | 0 | 79.2 / 120.9 | 10 |
| workshop-yard | LSS | 4 | 18 / 55 / 55 / 32 | 0 | 2 | 0 | 93.8 / 151.9 | 14 |
| workshop-yard | CTF | 2 | 88 / 72 | 0 | 0 | 25 | 84.9 / 146.4 | 13 |
| workshop-yard | CTF | 3 | 160 / 0 | 0 | 0 | 12 | 58.2 / 110.2 | 16 |
| workshop-yard | CTF | 4 | 39 / 120 | 1 | 1 | 41 | 92.4 / 169.9 | 12 |

## Capture the Flag smoke check

Run `build/snowstorm_sweep data /tmp/ctf.csv /tmp/ctf.md 1 0 --ctf frosty-crossroads`
for one match in each of 48 configurations. The CSV uses A and B for team
wins and 0 for a draw. Per-slot scores count flags delivered. Team totals
sum P1/P3 and P2/P4 respectively.

In a seed-zero Release run, A won 4 of 16 duels, all 16 uneven 2v1 matches
and 8 of 16 matches with four players. These are smoke checks on one map.
Test both sides with humans before drawing balance conclusions.

The historical runs below predate Capture the Flag. Current unfiltered and
`--objectives` sweeps also include the new mode.

## Pacing follow-up

Release build, GNU C++ 15.2.0 on Linux. The follow-up ran 10 matches per
cell using seeds 100–109, for 4,800 matches across the 480 KotH and Last
Snowman cells. FFA was outside this run. The same five maps, slot counts,
difficulty groups, presets, gifts settings and Dynamic weather were used.

```sh
build-local/snowstorm_sweep data /tmp/petrel-pacing.csv /tmp/petrel-pacing.md 10 100 --objectives
build-local/snowstorm_sweep data /tmp/petrel-pacing-polar.csv /tmp/petrel-pacing-polar.md 10 100 --objectives polar-loop
```

The first process was stopped after ten minutes. The comparison uses its four
complete maps and the full Polar Loop shard, discarding the partial Polar Loop
output from the first process. Coverage was checked for every cell and seed.

Durations are in seconds. Before uses three matches per cell (seeds 100–102)
and after uses ten. The original run and its per-cell rows follow below.
AI-vs-AI results do not replace human playtests.

| Mode | Preset | Before median / P90 | Before timeout | Before draw | After median / P90 | After timeout | After draw |
|---|---|---:|---:|---:|---:|---:|---:|
| King of the Hill | Both | 51.8 / 114.7 | 0.0% | 0.0% | 180.0 / 300.0 | 33.5% | 2.5% |
| King of the Hill | Quick | 34.7 / 58.3 | 0.0% | 0.0% | 127.6 / 180.0 | 20.7% | 2.6% |
| King of the Hill | Standard | 82.8 / 131.6 | 0.0% | 0.0% | 288.0 / 300.0 | 46.4% | 2.4% |
| Last Snowman Standing | Both | 19.1 / 42.0 | 0.0% | 1.9% | 80.5 / 124.4 | 2.2% | 0.8% |
| Last Snowman Standing | Quick | 19.1 / 42.0 | 0.0% | 1.9% | 80.5 / 124.4 | 3.0% | 1.0% |
| Last Snowman Standing | Standard | 19.1 / 42.0 | 0.0% | 1.9% | 80.5 / 124.4 | 1.5% | 0.6% |

- King of the Hill had 805 timeouts and 60 draws in 2,400 matches.
  Ninety-three of 240 cells exceeded 30% timeouts. Standard timeouts by slot
  count were 4/400 with two slots, 179/400 with three and 374/400 with four.
  See the player-count comparison below for the revised targets.
- Last Snowman had 54 timeouts and 19 draws in 2,400 matches.
  Five of 240 cells exceeded 30% timeouts. All five were two Hard bots on
  Split Ridge or Polar Loop. The existing time presets and presents settings
  remain in use.
- Restricting the follow-up to the original three seeds gives medians of
  180.0 seconds for KotH and 80.2 seconds for Last Snowman.

### Player-count targets

The Release KotH rerun used the same 240 cells and seeds 100–109 as the
pacing follow-up. Each preset row covers 400 matches across all five native
maps, Easy, Normal, Hard and Mixed bots, and presents off and on. Rows labelled Both
combine 800 matches per player count. Weather stayed Dynamic,
slides stayed Classic and each capture point still took 30 sole-occupancy
ticks. The time limits stayed at 180 and 300 seconds.

```sh
for map in frosty-crossroads frosty-clearing snowfort-courtyard split-ridge polar-loop
do
    build-local/snowstorm_sweep data "/tmp/hill-$map.csv" "/tmp/hill-$map.md" 10 100 --koth "$map"
done
```

The earlier run used 30/60 points for all counts. The rerun used Quick/Standard targets
of 30/60, 20/40 and 15/30 for two, three and four players respectively.
Durations are in seconds. Each comparison uses the same cells and seeds.

| Players | Preset | Before median / P90 | Before timeout | Before draw | After median / P90 | After timeout | After draw |
|---:|---|---:|---:|---:|---:|---:|---:|
| 2 | Both | 117.5 / 219.0 | 0.62% | 0.25% | 117.5 / 219.0 | 0.62% | 0.25% |
| 2 | Quick | 80.7 / 115.7 | 0.25% | 0.00% | 80.7 / 115.7 | 0.25% | 0.00% |
| 2 | Standard | 172.8 / 238.9 | 1.00% | 0.50% | 172.8 / 238.9 | 1.00% | 0.50% |
| 3 | Both | 180.0 / 300.0 | 26.88% | 1.62% | 118.7 / 221.3 | 0.00% | 0.00% |
| 3 | Quick | 131.2 / 178.6 | 9.00% | 0.75% | 80.9 / 113.9 | 0.00% | 0.00% |
| 3 | Standard | 291.6 / 300.0 | 44.75% | 2.50% | 186.5 / 237.6 | 0.00% | 0.00% |
| 4 | Both | 191.1 / 300.0 | 73.12% | 5.62% | 123.7 / 221.5 | 0.38% | 0.12% |
| 4 | Quick | 180.0 / 180.0 | 52.75% | 7.00% | 81.8 / 116.2 | 0.00% | 0.00% |
| 4 | Standard | 300.0 / 300.0 | 93.50% | 4.25% | 183.5 / 245.1 | 0.75% | 0.25% |

All 800 two-player rows matched the prior run. Three-player Standard timeouts
fell from 179 to 0 and four-player Standard timeouts from 374 to 3 out of
400 each. Quick had no timeouts with three or four players. Overall, 2,392
of 2,400 matches ended on score, with eight timeouts and three draws. Human
pacing and balance checks remain pending.

## Initial sweep

Seeds 100 through 102, inclusive, per cell. Weather is Dynamic and slides are Classic. Fixed simulation ticks. Mixed difficulty rotates Easy, Normal and Hard through spawn slots. Initial spawn IDs follow arena order. Win shares include draws in the denominator. Power win rates use one observation per player/match with a pickup of that power. AI-vs-AI results do not replace human playtests.

## Run

Release build, GNU C++ 15.2.0 on Linux. 720 cells, three matches each,
for 2,160 matches total. Seeds 100–102 inclusive. The run took 3m51s.

```sh
build-local/snowstorm_sweep data /tmp/petrel-sweep.csv /tmp/petrel-sweep.md 3 100
```

The default is 50 matches per cell. This recorded run uses three to cover the
entire matrix quickly. With three matches, a decisive two-player cell always
falls outside the 35–65% band. Treat spawn flags as cases to replay and compare
after swapping slots. Short fights can also repeat across seeds before weather
or present changes affect them.

## Findings

- Free for All produced all 112 timeouts (15.6% of 720 FFA matches), 27 draws
  and 51 score gaps of at least 60 seconds. Fifty-six cells exceeded 30%
  timeouts and 31 contained a score gap. Revisit Normal and Hard bots on the
  cover maps in particular. FFA median duration was 148.2 seconds.
- The sweep flagged spawn share in 627 cells. In four-Hard Free for All on
  Frosty Clearing with gifts off, spawn ID 2 won all three seeds in both
  presets. In four-Hard Last Snowman on the same map with gifts off, spawn ID 3
  won all three seeds in both presets. These are playtest comparisons.
- KotH had no timeouts or draws. Its median duration was 51.8 seconds and
  7.3% of all KotH ticks were contested. Test whether human players contest for
  longer and ask about keeping versus draining banked progress.
- Last Snowman had a 19.1-second median, no timeouts and 14 draws from mutual
  elimination. Compare with human pacing and the wait after elimination.
- Across gifts-enabled cells, holder win rates were 32.8% for Giant Snowball,
  34.0% for Triple Shot, 36.7% for Frost Shield and 33.2% for Quick Build.
  Each estimate pools player counts and roles. It describes an association
  with pickup, without controlling for who was already ahead.
- Every simulated match completed. The sweep did not establish a crash,
  stuck AI or unreachable objective. Gameplay rules and tuning were unchanged.

The score-gap flag includes the start and end of score-based matches. KO/min
counts all players knocked out, including environmental knockouts. Median and
P90 are in seconds. Capture shares use sole-occupancy ticks. Contested share
uses the full match duration. Slot/spawn columns list initial spawn IDs in
slot order.

| Map | Mode | Players | AI | Gifts | Preset | Slot/spawn wins % | Draw % | Timeout % | Median / P90 s | KO/min | Capture share % | Contested % | LSS median s | Pickups / winner % (Giant, Triple, Shield, Build) | Walls | Flags |
|---|---|---:|---|---|---|---|---:|---:|---|---:|---|---:|---:|---|---:|---|
| frosty-crossroads | FFA | 2 | Easy | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 138.7 / 144.5 | 4.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 45 | Spawn share.  |
| frosty-crossroads | FFA | 2 | Easy | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 234.6 / 293.7 | 4.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 84 | Spawn share.  |
| frosty-crossroads | FFA | 2 | Easy | 1 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 110.2 / 151.4 | 4.4 |  | 0.0 |  | 2/0.0, 4/50.0, 3/66.7, 3/0.0 | 36 | Spawn share.  |
| frosty-crossroads | FFA | 2 | Easy | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 277.7 / 295.0 | 4.2 |  | 0.0 |  | 4/50.0, 9/40.0, 8/40.0, 6/50.0 | 82 | Spawn share. 1 stalled (60s). |
| frosty-crossroads | FFA | 2 | Normal | 0 | Quick | 0: 33.3, 1: 33.3 | 33.3 | 33.3 | 154.6 / 180.0 | 3.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 78 | Spawn share. Timeout.  |
| frosty-crossroads | FFA | 2 | Normal | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 66.7 | 300.0 / 300.0 | 3.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 159 | Spawn share. Timeout.  |
| frosty-crossroads | FFA | 2 | Normal | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 66.7 | 180.0 / 180.0 | 2.5 |  | 0.0 |  | 4/100.0, 1/100.0, 2/50.0, 4/33.3 | 85 | Spawn share. Timeout.  |
| frosty-crossroads | FFA | 2 | Normal | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 66.7 | 300.0 / 300.0 | 2.7 |  | 0.0 |  | 5/66.7, 3/33.3, 7/60.0, 9/50.0 | 167 | Spawn share. Timeout.  |
| frosty-crossroads | FFA | 2 | Hard | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 166.7 / 178.4 | 2.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 86 | Spawn share. 1 stalled (60s). |
| frosty-crossroads | FFA | 2 | Hard | 0 | Standard | 0: 33.3, 1: 33.3 | 33.3 | 66.7 | 300.0 / 300.0 | 2.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 145 | Spawn share. Timeout. 1 stalled (60s). |
| frosty-crossroads | FFA | 2 | Hard | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 143.8 / 180.0 | 2.7 |  | 0.0 |  | 2/100.0, 4/66.7, 5/66.7, 5/50.0 | 63 | Spawn share. Timeout. 1 stalled (60s). |
| frosty-crossroads | FFA | 2 | Hard | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 100.0 | 300.0 / 300.0 | 2.6 |  | 0.0 |  | 2/0.0, 8/50.0, 9/40.0, 9/60.0 | 136 | Spawn share. Timeout. 1 stalled (60s). |
| frosty-crossroads | FFA | 2 | Mixed | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 109.0 / 116.4 | 4.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 36 | Spawn share.  |
| frosty-crossroads | FFA | 2 | Mixed | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 182.9 / 200.2 | 4.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 72 | Spawn share.  |
| frosty-crossroads | FFA | 2 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 70.7 / 130.5 | 4.9 |  | 0.0 |  | 2/50.0, 5/66.7, 2/0.0, 2/50.0 | 30 | Spawn share.  |
| frosty-crossroads | FFA | 2 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 132.2 / 300.0 | 4.2 |  | 0.0 |  | 2/50.0, 7/66.7, 6/25.0, 5/50.0 | 79 | Spawn share. Timeout.  |
| frosty-crossroads | FFA | 3 | Easy | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 78.8 / 80.4 | 9.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 49 |  |
| frosty-crossroads | FFA | 3 | Easy | 0 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 148.5 / 154.6 | 8.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 86 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Easy | 1 | Quick | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 86.6 / 100.9 | 8.0 |  | 0.0 |  | 2/0.0, 2/0.0, 3/33.3, 4/33.3 | 56 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Easy | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 185.0 / 188.3 | 8.4 |  | 0.0 |  | 4/50.0, 4/0.0, 9/28.6, 8/60.0 | 106 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Normal | 0 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 126.3 / 142.4 | 6.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 97 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Normal | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 236.0 / 236.7 | 6.8 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 183 |  |
| frosty-crossroads | FFA | 3 | Normal | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 84.6 / 87.8 | 7.3 |  | 0.0 |  | 2/50.0, 4/33.3, 1/100.0, 3/0.0 | 78 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Normal | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 207.5 / 216.4 | 7.1 |  | 0.0 |  | 3/33.3, 7/25.0, 9/33.3, 10/20.0 | 173 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Hard | 0 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 80.5 / 104.1 | 7.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 68 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Hard | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 199.8 / 219.0 | 6.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 156 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Hard | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 105.5 / 117.9 | 5.9 |  | 0.0 |  | 3/0.0, 2/0.0, 3/66.7, 4/66.7 | 89 |  |
| frosty-crossroads | FFA | 3 | Hard | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 208.9 / 220.1 | 6.6 |  | 0.0 |  | 5/33.3, 4/33.3, 4/50.0, 10/33.3 | 168 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 64.4 / 85.4 | 8.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 49 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Mixed | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 148.8 / 170.4 | 8.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 106 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Mixed | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 47.8 / 51.9 | 9.0 |  | 0.0 |  | 3/33.3, 2/50.0, 0/-, 0/- | 30 | Spawn share.  |
| frosty-crossroads | FFA | 3 | Mixed | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 107.9 / 162.6 | 8.0 |  | 0.0 |  | 3/66.7, 5/25.0, 5/33.3, 5/25.0 | 94 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Easy | 0 | Quick | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 41.1 / 57.6 | 15.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 39 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Easy | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 144.4 / 145.7 | 13.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 106 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Easy | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 51.1 / 52.9 | 14.7 |  | 0.0 |  | 4/25.0, 4/0.0, 2/0.0, 1/0.0 | 48 |  |
| frosty-crossroads | FFA | 4 | Easy | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 117.3 / 144.6 | 14.2 |  | 0.0 |  | 5/20.0, 9/16.7, 8/25.0, 5/20.0 | 107 |  |
| frosty-crossroads | FFA | 4 | Normal | 0 | Quick | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 62.5 / 82.1 | 11.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 70 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Normal | 0 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 157.7 / 175.0 | 10.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 167 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Normal | 1 | Quick | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 79.0 / 88.8 | 10.3 |  | 0.0 |  | 6/25.0, 3/33.3, 5/25.0, 4/25.0 | 81 |  |
| frosty-crossroads | FFA | 4 | Normal | 1 | Standard | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 185.8 / 207.8 | 10.5 |  | 0.0 |  | 7/20.0, 11/25.0, 10/28.6, 10/25.0 | 171 |  |
| frosty-crossroads | FFA | 4 | Hard | 0 | Quick | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 88.7 / 89.7 | 9.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 96 |  |
| frosty-crossroads | FFA | 4 | Hard | 0 | Standard | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 191.3 / 198.4 | 10.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 201 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Hard | 1 | Quick | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 90.3 / 109.8 | 9.4 |  | 0.0 |  | 5/0.0, 5/20.0, 2/50.0, 1/0.0 | 106 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Hard | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 182.8 / 219.2 | 10.4 |  | 0.0 |  | 6/20.0, 9/14.3, 5/20.0, 10/33.3 | 218 |  |
| frosty-crossroads | FFA | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 35.3 / 67.0 | 10.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 33 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 125.2 / 179.1 | 11.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 125 | Spawn share.  |
| frosty-crossroads | FFA | 4 | Mixed | 1 | Quick | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 43.1 / 65.2 | 10.7 |  | 0.0 |  | 4/25.0, 1/0.0, 1/0.0, 1/0.0 | 46 |  |
| frosty-crossroads | FFA | 4 | Mixed | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 127.4 / 129.0 | 11.1 |  | 0.0 |  | 6/40.0, 6/40.0, 4/0.0, 4/0.0 | 111 |  |
| frosty-crossroads | KotH | 2 | Easy | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 12.7 / 22.2 | 6.6 | 68.4, 31.6 | 4.1 |  | 0/-, 0/-, 0/-, 0/- | 2 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Easy | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 35.0 / 38.2 | 6.7 | 59.3, 40.7 | 1.7 |  | 0/-, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Easy | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 12.7 / 20.8 | 6.9 | 68.4, 31.6 | 1.0 |  | 1/0.0, 2/50.0, 0/-, 0/- | 3 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Easy | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 42.6 / 53.1 | 6.6 | 55.8, 44.2 | 1.2 |  | 3/0.0, 2/100.0, 1/0.0, 0/- | 12 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Normal | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 28.0 / 32.2 | 3.5 | 44.2, 55.8 | 1.0 |  | 0/-, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Normal | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 70.7 / 71.7 | 3.6 | 54.3, 45.7 | 0.9 |  | 0/-, 0/-, 0/-, 0/- | 25 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Normal | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 28.7 / 32.5 | 3.4 | 48.4, 51.6 | 1.3 |  | 0/-, 1/0.0, 0/-, 1/100.0 | 11 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Normal | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 71.2 / 89.8 | 3.5 | 49.3, 50.7 | 6.7 |  | 2/0.0, 3/50.0, 0/-, 1/100.0 | 29 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Hard | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 21.5 / 23.0 | 3.8 | 64.5, 35.5 | 4.4 |  | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Hard | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 94.7 / 100.2 | 4.0 | 54.0, 46.0 | 13.2 |  | 0/-, 0/-, 0/-, 0/- | 43 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Hard | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 23.0 / 29.1 | 2.6 | 62.4, 37.6 | 14.0 |  | 0/-, 1/100.0, 0/-, 0/- | 10 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Hard | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 68.6 / 100.5 | 4.0 | 55.1, 44.9 | 7.4 |  | 3/50.0, 3/100.0, 1/100.0, 1/0.0 | 35 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 23.1 / 54.7 | 4.0 | 62.8, 37.2 | 13.5 |  | 0/-, 0/-, 0/-, 0/- | 7 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 49.9 / 101.7 | 4.1 | 51.3, 48.7 | 11.9 |  | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 23.1 / 57.0 | 5.1 | 57.4, 42.6 | 8.4 |  | 2/50.0, 3/100.0, 0/-, 0/- | 8 | Spawn share.  |
| frosty-crossroads | KotH | 2 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 47.6 / 85.1 | 5.2 | 46.8, 53.2 | 5.4 |  | 5/33.3, 3/50.0, 0/-, 0/- | 15 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Easy | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 24.9 / 49.3 | 12.0 | 29.5, 31.6, 38.9 | 25.5 |  | 0/-, 0/-, 0/-, 0/- | 9 |  |
| frosty-crossroads | KotH | 3 | Easy | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 58.0 / 95.1 | 13.0 | 29.8, 29.9, 40.2 | 21.1 |  | 0/-, 0/-, 0/-, 0/- | 28 |  |
| frosty-crossroads | KotH | 3 | Easy | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 49.3 / 51.3 | 13.4 | 36.4, 32.0, 31.6 | 21.9 |  | 3/50.0, 1/0.0, 0/-, 0/- | 14 |  |
| frosty-crossroads | KotH | 3 | Easy | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 70.1 / 73.8 | 13.3 | 29.1, 38.8, 32.1 | 14.5 |  | 6/25.0, 3/0.0, 2/50.0, 1/0.0 | 30 |  |
| frosty-crossroads | KotH | 3 | Normal | 0 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 43.2 / 44.7 | 8.9 | 59.4, 25.7, 15.0 | 3.8 |  | 0/-, 0/-, 0/-, 0/- | 19 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Normal | 0 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 95.4 / 131.1 | 9.2 | 42.5, 26.7, 30.8 | 5.7 |  | 0/-, 0/-, 0/-, 0/- | 59 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Normal | 1 | Quick | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 20.7 / 52.9 | 9.1 | 66.7, 18.7, 14.6 | 2.2 |  | 2/0.0, 3/66.7, 0/-, 0/- | 16 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Normal | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 72.3 / 111.2 | 8.7 | 51.5, 31.8, 16.7 | 2.9 |  | 5/40.0, 5/25.0, 3/33.3, 1/0.0 | 47 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Hard | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 26.2 / 33.8 | 6.1 | 57.6, 40.0, 2.3 | 2.6 |  | 0/-, 0/-, 0/-, 0/- | 11 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Hard | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 55.0 / 80.0 | 6.9 | 46.6, 43.3, 10.1 | 6.8 |  | 0/-, 0/-, 0/-, 0/- | 27 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Hard | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 26.5 / 40.8 | 7.1 | 54.0, 42.0, 4.0 | 5.4 |  | 1/0.0, 2/0.0, 0/-, 0/- | 19 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Hard | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 86.3 / 100.9 | 7.7 | 36.6, 39.2, 24.2 | 3.1 |  | 4/33.3, 3/33.3, 0/-, 0/- | 48 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Mixed | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 37.5 / 53.8 | 11.9 | 45.1, 37.7, 17.3 | 5.0 |  | 0/-, 0/-, 0/-, 0/- | 25 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 77.6 / 115.3 | 10.8 | 42.2, 36.9, 20.9 | 5.3 |  | 0/-, 0/-, 0/-, 0/- | 58 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 24.8 / 40.1 | 9.9 | 57.6, 32.2, 10.1 | 5.5 |  | 1/0.0, 3/66.7, 0/-, 0/- | 17 | Spawn share.  |
| frosty-crossroads | KotH | 3 | Mixed | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 108.3 / 113.8 | 10.8 | 41.7, 24.2, 34.0 | 9.0 |  | 6/20.0, 4/50.0, 4/50.0, 1/0.0 | 63 |  |
| frosty-crossroads | KotH | 4 | Easy | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 40.0 / 57.5 | 18.5 | 20.3, 35.0, 31.9, 12.7 | 32.3 |  | 0/-, 0/-, 0/-, 0/- | 26 |  |
| frosty-crossroads | KotH | 4 | Easy | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 111.2 / 113.0 | 18.8 | 22.3, 32.6, 28.8, 16.3 | 29.7 |  | 0/-, 0/-, 0/-, 0/- | 57 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Easy | 1 | Quick | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 54.4 / 56.6 | 19.4 | 23.0, 20.0, 37.9, 19.1 | 21.7 |  | 2/50.0, 4/0.0, 2/0.0, 1/0.0 | 25 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Easy | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 97.6 / 131.0 | 20.0 | 28.2, 20.6, 30.3, 20.8 | 21.6 |  | 6/50.0, 9/0.0, 5/40.0, 4/0.0 | 59 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Normal | 0 | Quick | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 48.8 / 54.7 | 13.7 | 28.9, 20.4, 24.1, 26.6 | 3.2 |  | 0/-, 0/-, 0/-, 0/- | 46 |  |
| frosty-crossroads | KotH | 4 | Normal | 0 | Standard | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 128.2 / 158.4 | 13.8 | 23.3, 25.1, 22.1, 29.5 | 4.4 |  | 0/-, 0/-, 0/-, 0/- | 129 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Normal | 1 | Quick | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 66.8 / 82.9 | 12.8 | 38.8, 14.3, 21.9, 25.1 | 1.1 |  | 4/25.0, 2/50.0, 1/100.0, 1/100.0 | 65 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Normal | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 187.7 / 189.5 | 13.2 | 32.5, 18.5, 21.5, 27.5 | 3.1 |  | 5/20.0, 7/40.0, 3/66.7, 5/50.0 | 162 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Hard | 0 | Quick | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 43.3 / 64.5 | 11.6 | 26.1, 13.3, 27.6, 33.0 | 4.8 |  | 0/-, 0/-, 0/-, 0/- | 51 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Hard | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 162.3 / 186.4 | 13.6 | 28.2, 25.3, 23.7, 22.8 | 4.3 |  | 0/-, 0/-, 0/-, 0/- | 161 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Hard | 1 | Quick | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 41.0 / 86.4 | 13.0 | 36.2, 18.4, 21.1, 24.2 | 2.4 |  | 2/0.0, 3/33.3, 2/50.0, 1/100.0 | 54 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Hard | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 130.5 / 158.6 | 13.4 | 35.1, 17.9, 25.8, 21.2 | 2.8 |  | 5/20.0, 7/33.3, 6/40.0, 5/40.0 | 135 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 0.0, 2: 66.7, 3: 33.3 | 0.0 | 0.0 | 68.2 / 75.8 | 15.6 | 31.8, 19.1, 26.9, 22.3 | 8.0 |  | 0/-, 0/-, 0/-, 0/- | 56 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 146.2 / 184.1 | 16.4 | 27.8, 24.1, 22.7, 25.4 | 6.2 |  | 0/-, 0/-, 0/-, 0/- | 131 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Mixed | 1 | Quick | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 52.0 / 83.5 | 14.5 | 35.0, 20.1, 22.9, 22.0 | 5.1 |  | 5/25.0, 4/33.3, 1/0.0, 0/- | 47 | Spawn share.  |
| frosty-crossroads | KotH | 4 | Mixed | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 112.1 / 155.2 | 15.2 | 31.9, 21.8, 19.1, 27.2 | 6.8 |  | 5/25.0, 6/25.0, 5/50.0, 6/20.0 | 104 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Easy | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 9.1 / 9.1 | 6.6 |  | 0.0 | 9.1 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Easy | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 9.1 / 9.1 | 6.6 |  | 0.0 | 9.1 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Easy | 1 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 9.1 / 9.1 | 6.6 |  | 0.0 | 9.1 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Easy | 1 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 9.1 / 9.1 | 6.6 |  | 0.0 | 9.1 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Normal | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 21.6 / 22.8 | 2.7 |  | 0.0 | 21.6 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Normal | 0 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 21.6 / 22.8 | 2.7 |  | 0.0 | 21.6 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Normal | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 21.6 / 43.4 | 2.1 |  | 0.0 | 21.6 | 2/100.0, 0/-, 0/-, 0/- | 16 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Normal | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 21.6 / 43.4 | 2.1 |  | 0.0 | 21.6 | 2/100.0, 0/-, 0/-, 0/- | 16 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Hard | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 18.4 / 18.4 | 3.3 |  | 0.0 | 18.4 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Hard | 0 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 18.4 / 18.4 | 3.3 |  | 0.0 | 18.4 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Hard | 1 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 18.4 / 21.6 | 3.1 |  | 0.0 | 18.4 | 0/-, 0/-, 0/-, 1/0.0 | 11 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Hard | 1 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 18.4 / 21.6 | 3.1 |  | 0.0 | 18.4 | 0/-, 0/-, 0/-, 1/0.0 | 11 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 6.9 / 7.9 | 8.7 |  | 0.0 | 6.9 | 0/-, 0/-, 0/-, 0/- | 2 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 6.9 / 7.9 | 8.7 |  | 0.0 | 6.9 | 0/-, 0/-, 0/-, 0/- | 2 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 6.9 / 7.9 | 8.7 |  | 0.0 | 6.9 | 0/-, 0/-, 0/-, 0/- | 2 | Spawn share.  |
| frosty-crossroads | LSS | 2 | Mixed | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 6.9 / 7.9 | 8.7 |  | 0.0 | 6.9 | 0/-, 0/-, 0/-, 0/- | 2 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Easy | 0 | Quick | 0: 0.0, 1: 0.0, 2: 0.0 | 100.0 | 0.0 | 17.4 / 17.4 | 10.4 |  | 0.0 | 17.4 | 0/-, 0/-, 0/-, 0/- | 12 |  |
| frosty-crossroads | LSS | 3 | Easy | 0 | Standard | 0: 0.0, 1: 0.0, 2: 0.0 | 100.0 | 0.0 | 17.4 / 17.4 | 10.4 |  | 0.0 | 17.4 | 0/-, 0/-, 0/-, 0/- | 12 |  |
| frosty-crossroads | LSS | 3 | Easy | 1 | Quick | 0: 0.0, 1: 0.0, 2: 0.0 | 100.0 | 0.0 | 17.4 / 17.4 | 10.4 |  | 0.0 | 17.4 | 0/-, 0/-, 0/-, 0/- | 12 |  |
| frosty-crossroads | LSS | 3 | Easy | 1 | Standard | 0: 0.0, 1: 0.0, 2: 0.0 | 100.0 | 0.0 | 17.4 / 17.4 | 10.4 |  | 0.0 | 17.4 | 0/-, 0/-, 0/-, 0/- | 12 |  |
| frosty-crossroads | LSS | 3 | Normal | 0 | Quick | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 13.7 / 13.7 | 8.8 |  | 0.0 | 13.7 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Normal | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 13.7 / 13.7 | 8.8 |  | 0.0 | 13.7 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Normal | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 13.7 / 15.8 | 8.3 |  | 0.0 | 13.7 | 1/100.0, 0/-, 0/-, 0/- | 13 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Normal | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 13.7 / 15.8 | 8.3 |  | 0.0 | 13.7 | 1/100.0, 0/-, 0/-, 0/- | 13 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Hard | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 17.0 / 17.0 | 7.1 |  | 0.0 | 17.0 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Hard | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 17.0 / 17.0 | 7.1 |  | 0.0 | 17.0 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Hard | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 17.0 / 48.5 | 4.4 |  | 0.0 | 17.0 | 2/0.0, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Hard | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 17.0 / 48.5 | 4.4 |  | 0.0 | 17.0 | 2/0.0, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 15.9 / 18.6 | 8.9 |  | 0.0 | 15.9 | 0/-, 0/-, 0/-, 0/- | 7 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Mixed | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 15.9 / 18.6 | 8.9 |  | 0.0 | 15.9 | 0/-, 0/-, 0/-, 0/- | 7 | Spawn share.  |
| frosty-crossroads | LSS | 3 | Mixed | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 15.9 / 33.2 | 6.5 |  | 0.0 | 15.9 | 1/0.0, 1/100.0, 0/-, 0/- | 13 |  |
| frosty-crossroads | LSS | 3 | Mixed | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 15.9 / 33.2 | 6.5 |  | 0.0 | 15.9 | 1/0.0, 1/100.0, 0/-, 0/- | 13 |  |
| frosty-crossroads | LSS | 4 | Easy | 0 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 14.4 / 14.4 | 12.5 |  | 0.0 | 14.4 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Easy | 0 | Standard | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 14.4 / 14.4 | 12.5 |  | 0.0 | 14.4 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Easy | 1 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 14.4 / 17.2 | 12.3 |  | 0.0 | 14.4 | 0/-, 2/100.0, 0/-, 0/- | 14 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Easy | 1 | Standard | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 14.4 / 17.2 | 12.3 |  | 0.0 | 14.4 | 0/-, 2/100.0, 0/-, 0/- | 14 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Normal | 0 | Quick | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 14.8 / 14.8 | 12.2 |  | 0.0 | 14.8 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Normal | 0 | Standard | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 14.8 / 14.8 | 12.2 |  | 0.0 | 14.8 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Normal | 1 | Quick | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 14.8 / 26.9 | 10.5 |  | 0.0 | 14.8 | 1/0.0, 1/100.0, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Normal | 1 | Standard | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 14.8 / 26.9 | 10.5 |  | 0.0 | 14.8 | 1/0.0, 1/100.0, 0/-, 0/- | 12 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 31.4 / 33.6 | 6.0 |  | 0.0 | 31.4 | 0/-, 0/-, 0/-, 0/- | 24 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Hard | 0 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 31.4 / 33.6 | 6.0 |  | 0.0 | 31.4 | 0/-, 0/-, 0/-, 0/- | 24 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Hard | 1 | Quick | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 33.6 / 71.8 | 4.3 |  | 0.0 | 33.6 | 1/100.0, 1/0.0, 0/-, 1/0.0 | 29 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Hard | 1 | Standard | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 33.6 / 71.8 | 4.3 |  | 0.0 | 33.6 | 1/100.0, 1/0.0, 0/-, 1/0.0 | 29 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 16.4 / 28.1 | 9.1 |  | 0.0 | 16.4 | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 16.4 / 28.1 | 9.1 |  | 0.0 | 16.4 | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Mixed | 1 | Quick | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 18.9 / 28.1 | 8.7 |  | 0.0 | 18.9 | 0/-, 1/0.0, 0/-, 0/- | 15 | Spawn share.  |
| frosty-crossroads | LSS | 4 | Mixed | 1 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 18.9 / 28.1 | 8.7 |  | 0.0 | 18.9 | 0/-, 1/0.0, 0/-, 0/- | 15 | Spawn share.  |
| frosty-clearing | FFA | 2 | Easy | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 116.6 / 132.5 | 4.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 35 | Spawn share.  |
| frosty-clearing | FFA | 2 | Easy | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 252.6 / 289.1 | 4.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 81 | Spawn share.  |
| frosty-clearing | FFA | 2 | Easy | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 110.9 / 112.8 | 4.7 |  | 0.0 |  | 2/100.0, 6/40.0, 2/50.0, 1/100.0 | 29 | Spawn share.  |
| frosty-clearing | FFA | 2 | Easy | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 245.3 / 250.3 | 4.4 |  | 0.0 |  | 3/100.0, 9/40.0, 4/66.7, 4/33.3 | 69 | Spawn share.  |
| frosty-clearing | FFA | 2 | Normal | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 33.3 | 168.0 / 180.0 | 2.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 93 | Spawn share. Timeout.  |
| frosty-clearing | FFA | 2 | Normal | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 100.0 | 300.0 / 300.0 | 2.8 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 151 | Spawn share. Timeout.  |
| frosty-clearing | FFA | 2 | Normal | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 179.1 / 180.0 | 3.1 |  | 0.0 |  | 3/100.0, 3/50.0, 2/50.0, 6/50.0 | 91 | Spawn share. Timeout.  |
| frosty-clearing | FFA | 2 | Normal | 1 | Standard | 0: 33.3, 1: 33.3 | 33.3 | 100.0 | 300.0 / 300.0 | 3.3 |  | 0.0 |  | 5/33.3, 6/25.0, 6/40.0, 10/25.0 | 144 | Spawn share. Timeout.  |
| frosty-clearing | FFA | 2 | Hard | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 33.3 | 177.7 / 180.0 | 2.8 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 66 | Spawn share. Timeout. 1 stalled (60s). |
| frosty-clearing | FFA | 2 | Hard | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 100.0 | 300.0 / 300.0 | 2.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 136 | Spawn share. Timeout. 1 stalled (60s). |
| frosty-clearing | FFA | 2 | Hard | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 156.0 / 176.3 | 3.3 |  | 0.0 |  | 4/66.7, 5/60.0, 6/40.0, 4/66.7 | 75 | Spawn share.  |
| frosty-clearing | FFA | 2 | Hard | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 100.0 | 300.0 / 300.0 | 2.9 |  | 0.0 |  | 6/50.0, 6/60.0, 12/50.0, 9/60.0 | 140 | Spawn share. Timeout.  |
| frosty-clearing | FFA | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 68.0 / 156.8 | 4.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 50 | Spawn share.  |
| frosty-clearing | FFA | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 33.3 | 160.3 / 300.0 | 4.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 103 | Spawn share. Timeout.  |
| frosty-clearing | FFA | 2 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 56.4 / 163.2 | 4.0 |  | 0.0 |  | 4/66.7, 1/100.0, 2/50.0, 1/0.0 | 37 | Spawn share.  |
| frosty-clearing | FFA | 2 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 155.7 / 300.0 | 3.6 |  | 0.0 |  | 4/66.7, 1/100.0, 10/60.0, 4/33.3 | 92 | Spawn share. Timeout.  |
| frosty-clearing | FFA | 3 | Easy | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 58.4 / 68.4 | 9.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 34 |  |
| frosty-clearing | FFA | 3 | Easy | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 155.2 / 165.7 | 9.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 78 | Spawn share.  |
| frosty-clearing | FFA | 3 | Easy | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 47.9 / 54.0 | 8.9 |  | 0.0 |  | 4/25.0, 4/25.0, 1/0.0, 1/100.0 | 27 | Spawn share.  |
| frosty-clearing | FFA | 3 | Easy | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 176.5 / 202.6 | 8.5 |  | 0.0 |  | 4/0.0, 9/42.9, 8/25.0, 8/40.0 | 94 | Spawn share.  |
| frosty-clearing | FFA | 3 | Normal | 0 | Quick | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 81.7 / 137.4 | 6.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 73 | Spawn share.  |
| frosty-clearing | FFA | 3 | Normal | 0 | Standard | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 196.1 / 223.6 | 7.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 139 | Spawn share.  |
| frosty-clearing | FFA | 3 | Normal | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 80.9 / 86.9 | 6.6 |  | 0.0 |  | 2/0.0, 2/0.0, 2/0.0, 3/66.7 | 66 | Spawn share.  |
| frosty-clearing | FFA | 3 | Normal | 1 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 223.7 / 253.9 | 6.6 |  | 0.0 |  | 3/0.0, 7/25.0, 6/60.0, 8/37.5 | 170 | Spawn share.  |
| frosty-clearing | FFA | 3 | Hard | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 93.8 / 105.4 | 6.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 86 | Spawn share.  |
| frosty-clearing | FFA | 3 | Hard | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 183.6 / 203.4 | 7.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 160 | Spawn share.  |
| frosty-clearing | FFA | 3 | Hard | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 92.8 / 93.0 | 6.9 |  | 0.0 |  | 3/33.3, 6/75.0, 1/0.0, 3/0.0 | 78 | Spawn share.  |
| frosty-clearing | FFA | 3 | Hard | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 206.8 / 208.2 | 6.9 |  | 0.0 |  | 5/33.3, 9/42.9, 6/20.0, 8/20.0 | 163 | Spawn share.  |
| frosty-clearing | FFA | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 68.2 / 76.9 | 7.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 50 | Spawn share.  |
| frosty-clearing | FFA | 3 | Mixed | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 145.8 / 184.1 | 8.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 114 | Spawn share.  |
| frosty-clearing | FFA | 3 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 67.3 / 69.0 | 8.5 |  | 0.0 |  | 4/33.3, 3/33.3, 2/0.0, 2/0.0 | 42 | Spawn share.  |
| frosty-clearing | FFA | 3 | Mixed | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 142.7 / 175.1 | 8.1 |  | 0.0 |  | 4/33.3, 5/25.0, 7/33.3, 6/66.7 | 105 | Spawn share.  |
| frosty-clearing | FFA | 4 | Easy | 0 | Quick | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 47.7 / 57.6 | 14.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 38 | Spawn share.  |
| frosty-clearing | FFA | 4 | Easy | 0 | Standard | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 152.9 / 200.5 | 13.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 117 | Spawn share.  |
| frosty-clearing | FFA | 4 | Easy | 1 | Quick | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 62.5 / 64.0 | 14.3 |  | 0.0 |  | 6/20.0, 2/0.0, 2/50.0, 0/- | 42 | Spawn share.  |
| frosty-clearing | FFA | 4 | Easy | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 126.5 / 162.9 | 13.2 |  | 0.0 |  | 8/14.3, 8/40.0, 6/20.0, 5/25.0 | 112 | Spawn share.  |
| frosty-clearing | FFA | 4 | Normal | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 58.4 / 89.9 | 9.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 71 | Spawn share.  |
| frosty-clearing | FFA | 4 | Normal | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 213.8 / 246.1 | 9.8 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 181 | Spawn share.  |
| frosty-clearing | FFA | 4 | Normal | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 71.7 / 73.3 | 9.8 |  | 0.0 |  | 3/0.0, 3/50.0, 1/0.0, 0/- | 73 |  |
| frosty-clearing | FFA | 4 | Normal | 1 | Standard | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 189.7 / 201.9 | 9.8 |  | 0.0 |  | 4/33.3, 7/50.0, 6/20.0, 10/42.9 | 190 | Spawn share.  |
| frosty-clearing | FFA | 4 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 70.6 / 88.7 | 10.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 78 | Spawn share.  |
| frosty-clearing | FFA | 4 | Hard | 0 | Standard | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 159.3 / 163.0 | 11.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 172 | Spawn share.  |
| frosty-clearing | FFA | 4 | Hard | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 74.8 / 84.2 | 10.3 |  | 0.0 |  | 3/33.3, 4/25.0, 3/33.3, 1/0.0 | 80 | Spawn share.  |
| frosty-clearing | FFA | 4 | Hard | 1 | Standard | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 172.8 / 208.3 | 10.6 |  | 0.0 |  | 4/33.3, 11/25.0, 9/50.0, 6/40.0 | 186 |  |
| frosty-clearing | FFA | 4 | Mixed | 0 | Quick | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 67.5 / 75.2 | 11.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 53 | Spawn share.  |
| frosty-clearing | FFA | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 142.4 / 183.3 | 12.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 126 |  |
| frosty-clearing | FFA | 4 | Mixed | 1 | Quick | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 47.2 / 66.1 | 12.9 |  | 0.0 |  | 4/25.0, 3/33.3, 1/100.0, 0/- | 52 | Spawn share.  |
| frosty-clearing | FFA | 4 | Mixed | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 146.0 / 157.0 | 12.0 |  | 0.0 |  | 5/25.0, 7/40.0, 6/40.0, 6/40.0 | 154 | Spawn share.  |
| frosty-clearing | KotH | 2 | Easy | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 11.7 / 19.0 | 5.9 | 69.8, 30.2 | 1.8 |  | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | KotH | 2 | Easy | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 40.2 / 42.5 | 5.8 | 56.7, 43.3 | 3.9 |  | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| frosty-clearing | KotH | 2 | Easy | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 11.7 / 18.9 | 7.3 | 68.4, 31.6 | 1.8 |  | 1/0.0, 1/100.0, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | KotH | 2 | Easy | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 38.6 / 40.2 | 5.1 | 45.9, 54.1 | 3.4 |  | 1/0.0, 2/50.0, 1/0.0, 0/- | 8 | Spawn share.  |
| frosty-clearing | KotH | 2 | Normal | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 28.3 / 42.7 | 3.6 | 71.9, 28.1 | 1.4 |  | 0/-, 0/-, 0/-, 0/- | 11 | Spawn share.  |
| frosty-clearing | KotH | 2 | Normal | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 69.7 / 81.9 | 4.5 | 49.3, 50.7 | 1.4 |  | 0/-, 0/-, 0/-, 0/- | 27 | Spawn share.  |
| frosty-clearing | KotH | 2 | Normal | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 37.4 / 56.4 | 3.4 | 56.4, 43.6 | 3.5 |  | 3/0.0, 2/50.0, 0/-, 0/- | 13 | Spawn share.  |
| frosty-clearing | KotH | 2 | Normal | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 67.8 / 85.7 | 3.6 | 52.7, 47.3 | 5.2 |  | 3/0.0, 3/33.3, 1/100.0, 0/- | 26 | Spawn share.  |
| frosty-clearing | KotH | 2 | Hard | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 28.3 / 40.5 | 4.4 | 50.2, 49.8 | 9.4 |  | 0/-, 0/-, 0/-, 0/- | 11 | Spawn share.  |
| frosty-clearing | KotH | 2 | Hard | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 88.1 / 95.0 | 4.0 | 47.2, 52.8 | 9.2 |  | 0/-, 0/-, 0/-, 0/- | 45 | Spawn share.  |
| frosty-clearing | KotH | 2 | Hard | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 29.3 / 61.0 | 3.5 | 50.9, 49.1 | 6.8 |  | 2/0.0, 2/50.0, 0/-, 0/- | 18 | Spawn share.  |
| frosty-clearing | KotH | 2 | Hard | 1 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 83.9 / 85.7 | 3.8 | 60.6, 39.4 | 5.1 |  | 3/0.0, 4/66.7, 1/0.0, 1/100.0 | 37 | Spawn share.  |
| frosty-clearing | KotH | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 24.5 / 42.3 | 4.7 | 48.9, 51.1 | 1.9 |  | 0/-, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| frosty-clearing | KotH | 2 | Mixed | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 43.1 / 96.2 | 5.1 | 45.2, 54.8 | 2.9 |  | 0/-, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| frosty-clearing | KotH | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 24.5 / 35.0 | 5.1 | 48.9, 51.1 | 2.0 |  | 1/100.0, 2/50.0, 0/-, 0/- | 7 | Spawn share.  |
| frosty-clearing | KotH | 2 | Mixed | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 54.0 / 72.8 | 5.1 | 47.5, 52.5 | 4.8 |  | 1/100.0, 2/50.0, 0/-, 0/- | 19 | Spawn share.  |
| frosty-clearing | KotH | 3 | Easy | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 37.6 / 41.5 | 13.4 | 43.8, 40.4, 15.9 | 14.1 |  | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-clearing | KotH | 3 | Easy | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 70.6 / 87.4 | 14.7 | 41.1, 37.3, 21.6 | 11.1 |  | 0/-, 0/-, 0/-, 0/- | 30 | Spawn share.  |
| frosty-clearing | KotH | 3 | Easy | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 29.2 / 34.7 | 12.2 | 37.4, 46.7, 15.9 | 15.0 |  | 2/50.0, 0/-, 1/100.0, 1/0.0 | 12 | Spawn share.  |
| frosty-clearing | KotH | 3 | Easy | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 71.1 / 71.3 | 13.1 | 34.2, 45.0, 20.8 | 12.4 |  | 3/33.3, 2/50.0, 3/100.0, 1/0.0 | 28 | Spawn share.  |
| frosty-clearing | KotH | 3 | Normal | 0 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 42.4 / 73.2 | 7.6 | 49.6, 31.3, 19.1 | 3.8 |  | 0/-, 0/-, 0/-, 0/- | 26 | Spawn share.  |
| frosty-clearing | KotH | 3 | Normal | 0 | Standard | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 104.5 / 145.9 | 8.1 | 31.6, 24.6, 43.8 | 7.9 |  | 0/-, 0/-, 0/-, 0/- | 75 | Spawn share.  |
| frosty-clearing | KotH | 3 | Normal | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 41.3 / 56.6 | 9.4 | 50.3, 28.3, 21.4 | 1.7 |  | 1/0.0, 3/100.0, 0/-, 0/- | 27 | Spawn share.  |
| frosty-clearing | KotH | 3 | Normal | 1 | Standard | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 102.2 / 102.4 | 9.2 | 52.1, 27.3, 20.6 | 1.8 |  | 4/25.0, 6/50.0, 3/33.3, 2/0.0 | 70 | Spawn share.  |
| frosty-clearing | KotH | 3 | Hard | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 53.7 / 72.0 | 7.5 | 38.4, 39.4, 22.1 | 5.1 |  | 0/-, 0/-, 0/-, 0/- | 44 | Spawn share.  |
| frosty-clearing | KotH | 3 | Hard | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 123.2 / 136.2 | 9.0 | 45.0, 33.7, 21.4 | 4.1 |  | 0/-, 0/-, 0/-, 0/- | 81 | Spawn share.  |
| frosty-clearing | KotH | 3 | Hard | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 35.5 / 43.0 | 7.9 | 41.7, 21.9, 36.3 | 10.0 |  | 1/0.0, 3/33.3, 1/100.0, 0/- | 24 |  |
| frosty-clearing | KotH | 3 | Hard | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 86.5 / 124.7 | 8.6 | 50.7, 23.1, 26.2 | 6.6 |  | 3/0.0, 6/0.0, 3/66.7, 2/50.0 | 70 | Spawn share.  |
| frosty-clearing | KotH | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 38.9 / 42.5 | 12.4 | 26.4, 55.4, 18.2 | 4.6 |  | 0/-, 0/-, 0/-, 0/- | 22 | Spawn share.  |
| frosty-clearing | KotH | 3 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 89.1 / 98.0 | 11.3 | 35.4, 43.9, 20.7 | 3.7 |  | 0/-, 0/-, 0/-, 0/- | 53 | Spawn share.  |
| frosty-clearing | KotH | 3 | Mixed | 1 | Quick | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 37.8 / 69.5 | 10.8 | 38.5, 19.9, 41.6 | 14.3 |  | 3/33.3, 1/100.0, 1/100.0, 0/- | 28 | Spawn share.  |
| frosty-clearing | KotH | 3 | Mixed | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 102.4 / 108.2 | 9.4 | 39.0, 28.5, 32.5 | 13.4 |  | 6/16.7, 4/66.7, 4/66.7, 2/0.0 | 63 | Spawn share.  |
| frosty-clearing | KotH | 4 | Easy | 0 | Quick | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 41.2 / 51.7 | 19.7 | 34.8, 17.1, 21.1, 27.0 | 15.7 |  | 0/-, 0/-, 0/-, 0/- | 31 | Spawn share.  |
| frosty-clearing | KotH | 4 | Easy | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 93.2 / 114.5 | 20.1 | 31.3, 18.1, 29.0, 21.5 | 16.6 |  | 0/-, 0/-, 0/-, 0/- | 65 |  |
| frosty-clearing | KotH | 4 | Easy | 1 | Quick | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 41.0 / 46.6 | 21.6 | 29.7, 23.3, 13.9, 33.0 | 11.6 |  | 5/20.0, 3/33.3, 1/100.0, 1/100.0 | 26 |  |
| frosty-clearing | KotH | 4 | Easy | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 124.3 / 129.5 | 20.4 | 34.2, 22.4, 19.6, 23.9 | 21.2 |  | 8/0.0, 6/50.0, 3/66.7, 3/33.3 | 57 | Spawn share.  |
| frosty-clearing | KotH | 4 | Normal | 0 | Quick | 0: 0.0, 1: 0.0, 2: 66.7, 3: 33.3 | 0.0 | 0.0 | 54.1 / 63.5 | 13.7 | 26.1, 16.1, 30.9, 26.9 | 4.7 |  | 0/-, 0/-, 0/-, 0/- | 58 | Spawn share.  |
| frosty-clearing | KotH | 4 | Normal | 0 | Standard | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 130.9 / 173.8 | 14.4 | 31.1, 18.0, 28.6, 22.3 | 4.6 |  | 0/-, 0/-, 0/-, 0/- | 136 | Spawn share.  |
| frosty-clearing | KotH | 4 | Normal | 1 | Quick | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 49.3 / 71.8 | 13.5 | 30.3, 24.3, 16.3, 29.0 | 7.0 |  | 2/0.0, 3/0.0, 2/0.0, 1/0.0 | 45 | Spawn share.  |
| frosty-clearing | KotH | 4 | Normal | 1 | Standard | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 140.3 / 171.7 | 14.1 | 24.0, 28.7, 21.7, 25.7 | 4.2 |  | 4/33.3, 10/12.5, 5/20.0, 6/20.0 | 134 | Spawn share.  |
| frosty-clearing | KotH | 4 | Hard | 0 | Quick | 0: 66.7, 1: 33.3, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 96.2 / 109.5 | 13.4 | 26.6, 27.0, 21.1, 25.3 | 6.5 |  | 0/-, 0/-, 0/-, 0/- | 83 | Spawn share.  |
| frosty-clearing | KotH | 4 | Hard | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 128.2 / 155.0 | 12.9 | 33.7, 23.7, 19.3, 23.3 | 5.7 |  | 0/-, 0/-, 0/-, 0/- | 134 | Spawn share.  |
| frosty-clearing | KotH | 4 | Hard | 1 | Quick | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 53.1 / 87.1 | 14.3 | 35.5, 20.3, 30.7, 13.5 | 3.9 |  | 4/33.3, 4/0.0, 0/-, 2/0.0 | 63 | Spawn share.  |
| frosty-clearing | KotH | 4 | Hard | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 139.3 / 155.2 | 14.7 | 31.7, 19.2, 32.1, 16.9 | 3.1 |  | 7/16.7, 10/0.0, 5/25.0, 4/0.0 | 136 | Spawn share.  |
| frosty-clearing | KotH | 4 | Mixed | 0 | Quick | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 39.6 / 65.1 | 15.6 | 37.8, 28.2, 9.5, 24.5 | 9.0 |  | 0/-, 0/-, 0/-, 0/- | 41 |  |
| frosty-clearing | KotH | 4 | Mixed | 0 | Standard | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 127.1 / 147.4 | 16.7 | 25.9, 22.7, 24.4, 27.0 | 6.7 |  | 0/-, 0/-, 0/-, 0/- | 117 |  |
| frosty-clearing | KotH | 4 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 51.5 / 53.7 | 16.9 | 19.5, 33.6, 18.9, 28.0 | 5.6 |  | 5/25.0, 2/50.0, 1/0.0, 2/100.0 | 51 | Spawn share.  |
| frosty-clearing | KotH | 4 | Mixed | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 114.7 / 142.0 | 17.1 | 23.1, 25.9, 28.4, 22.5 | 4.6 |  | 6/40.0, 6/40.0, 6/20.0, 6/50.0 | 107 |  |
| frosty-clearing | LSS | 2 | Easy | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 9.6 / 9.6 | 6.3 |  | 0.0 | 9.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | LSS | 2 | Easy | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 9.6 / 9.6 | 6.3 |  | 0.0 | 9.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | LSS | 2 | Easy | 1 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 9.6 / 9.6 | 6.3 |  | 0.0 | 9.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | LSS | 2 | Easy | 1 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 9.6 / 9.6 | 6.3 |  | 0.0 | 9.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | LSS | 2 | Normal | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 34.4 / 35.5 | 1.9 |  | 0.0 | 34.4 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| frosty-clearing | LSS | 2 | Normal | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 34.4 / 35.5 | 1.9 |  | 0.0 | 34.4 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| frosty-clearing | LSS | 2 | Normal | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 35.5 / 37.5 | 1.7 |  | 0.0 | 35.5 | 2/100.0, 0/-, 0/-, 1/0.0 | 22 | Spawn share.  |
| frosty-clearing | LSS | 2 | Normal | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 35.5 / 37.5 | 1.7 |  | 0.0 | 35.5 | 2/100.0, 0/-, 0/-, 1/0.0 | 22 | Spawn share.  |
| frosty-clearing | LSS | 2 | Hard | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 11.2 / 11.2 | 5.3 |  | 0.0 | 11.2 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | LSS | 2 | Hard | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 11.2 / 11.2 | 5.3 |  | 0.0 | 11.2 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | LSS | 2 | Hard | 1 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 11.2 / 27.4 | 3.6 |  | 0.0 | 11.2 | 1/100.0, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| frosty-clearing | LSS | 2 | Hard | 1 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 11.2 / 27.4 | 3.6 |  | 0.0 | 11.2 | 1/100.0, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| frosty-clearing | LSS | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 6.9 / 14.2 | 7.1 |  | 0.0 | 6.9 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | LSS | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 6.9 / 14.2 | 7.1 |  | 0.0 | 6.9 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| frosty-clearing | LSS | 2 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 6.9 / 20.1 | 5.7 |  | 0.0 | 6.9 | 1/0.0, 0/-, 0/-, 0/- | 5 | Spawn share.  |
| frosty-clearing | LSS | 2 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 6.9 / 20.1 | 5.7 |  | 0.0 | 6.9 | 1/0.0, 0/-, 0/-, 0/- | 5 | Spawn share.  |
| frosty-clearing | LSS | 3 | Easy | 0 | Quick | 0: 0.0, 1: 0.0, 2: 66.7 | 33.3 | 0.0 | 27.8 / 29.0 | 5.2 |  | 0.0 | 27.8 | 0/-, 0/-, 0/-, 0/- | 7 | Spawn share.  |
| frosty-clearing | LSS | 3 | Easy | 0 | Standard | 0: 0.0, 1: 0.0, 2: 66.7 | 33.3 | 0.0 | 27.8 / 29.0 | 5.2 |  | 0.0 | 27.8 | 0/-, 0/-, 0/-, 0/- | 7 | Spawn share.  |
| frosty-clearing | LSS | 3 | Easy | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 27.8 / 29.6 | 4.7 |  | 0.0 | 27.8 | 1/100.0, 2/100.0, 0/-, 0/- | 4 | Spawn share.  |
| frosty-clearing | LSS | 3 | Easy | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 27.8 / 29.6 | 4.7 |  | 0.0 | 27.8 | 1/100.0, 2/100.0, 0/-, 0/- | 4 | Spawn share.  |
| frosty-clearing | LSS | 3 | Normal | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 24.0 / 35.8 | 4.4 |  | 0.0 | 24.0 | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share.  |
| frosty-clearing | LSS | 3 | Normal | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 24.0 / 35.8 | 4.4 |  | 0.0 | 24.0 | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share.  |
| frosty-clearing | LSS | 3 | Normal | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 24.0 / 38.7 | 4.6 |  | 0.0 | 24.0 | 2/50.0, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| frosty-clearing | LSS | 3 | Normal | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 24.0 / 38.7 | 4.6 |  | 0.0 | 24.0 | 2/50.0, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| frosty-clearing | LSS | 3 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 19.1 / 19.1 | 6.3 |  | 0.0 | 19.1 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| frosty-clearing | LSS | 3 | Hard | 0 | Standard | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 19.1 / 19.1 | 6.3 |  | 0.0 | 19.1 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| frosty-clearing | LSS | 3 | Hard | 1 | Quick | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 19.1 / 51.9 | 4.0 |  | 0.0 | 19.1 | 2/50.0, 0/-, 1/100.0, 0/- | 21 | Spawn share.  |
| frosty-clearing | LSS | 3 | Hard | 1 | Standard | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 19.1 / 51.9 | 4.0 |  | 0.0 | 19.1 | 2/50.0, 0/-, 1/100.0, 0/- | 21 | Spawn share.  |
| frosty-clearing | LSS | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 16.8 / 26.3 | 6.8 |  | 0.0 | 16.8 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-clearing | LSS | 3 | Mixed | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 16.8 / 26.3 | 6.8 |  | 0.0 | 16.8 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| frosty-clearing | LSS | 3 | Mixed | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 16.8 / 18.7 | 8.0 |  | 0.0 | 16.8 | 1/100.0, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| frosty-clearing | LSS | 3 | Mixed | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 16.8 / 18.7 | 8.0 |  | 0.0 | 16.8 | 1/100.0, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| frosty-clearing | LSS | 4 | Easy | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 19.6 / 19.6 | 9.2 |  | 0.0 | 19.6 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| frosty-clearing | LSS | 4 | Easy | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 19.6 / 19.6 | 9.2 |  | 0.0 | 19.6 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| frosty-clearing | LSS | 4 | Easy | 1 | Quick | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 19.6 / 21.2 | 8.9 |  | 0.0 | 19.6 | 1/100.0, 0/-, 0/-, 0/- | 16 | Spawn share.  |
| frosty-clearing | LSS | 4 | Easy | 1 | Standard | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 19.6 / 21.2 | 8.9 |  | 0.0 | 19.6 | 1/100.0, 0/-, 0/-, 0/- | 16 | Spawn share.  |
| frosty-clearing | LSS | 4 | Normal | 0 | Quick | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 26.2 / 43.4 | 5.7 |  | 0.0 | 26.2 | 0/-, 0/-, 0/-, 0/- | 28 | Spawn share.  |
| frosty-clearing | LSS | 4 | Normal | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 26.2 / 43.4 | 5.7 |  | 0.0 | 26.2 | 0/-, 0/-, 0/-, 0/- | 28 | Spawn share.  |
| frosty-clearing | LSS | 4 | Normal | 1 | Quick | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 27.4 / 43.4 | 5.8 |  | 0.0 | 27.4 | 2/50.0, 0/-, 0/-, 0/- | 29 | Spawn share.  |
| frosty-clearing | LSS | 4 | Normal | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 27.4 / 43.4 | 5.8 |  | 0.0 | 27.4 | 2/50.0, 0/-, 0/-, 0/- | 29 | Spawn share.  |
| frosty-clearing | LSS | 4 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 10.6 / 10.6 | 17.0 |  | 0.0 | 10.6 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| frosty-clearing | LSS | 4 | Hard | 0 | Standard | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 10.6 / 10.6 | 17.0 |  | 0.0 | 10.6 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| frosty-clearing | LSS | 4 | Hard | 1 | Quick | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 12.4 / 16.6 | 13.6 |  | 0.0 | 12.4 | 0/-, 2/0.0, 0/-, 0/- | 17 | Spawn share.  |
| frosty-clearing | LSS | 4 | Hard | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 12.4 / 16.6 | 13.6 |  | 0.0 | 12.4 | 0/-, 2/0.0, 0/-, 0/- | 17 | Spawn share.  |
| frosty-clearing | LSS | 4 | Mixed | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 16.4 / 17.5 | 11.4 |  | 0.0 | 16.4 | 0/-, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| frosty-clearing | LSS | 4 | Mixed | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 16.4 / 17.5 | 11.4 |  | 0.0 | 16.4 | 0/-, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| frosty-clearing | LSS | 4 | Mixed | 1 | Quick | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 16.4 / 18.7 | 11.2 |  | 0.0 | 16.4 | 0/-, 1/0.0, 0/-, 0/- | 11 | Spawn share.  |
| frosty-clearing | LSS | 4 | Mixed | 1 | Standard | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 16.4 / 18.7 | 11.2 |  | 0.0 | 16.4 | 0/-, 1/0.0, 0/-, 0/- | 11 | Spawn share.  |
| snowfort-courtyard | FFA | 2 | Easy | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 120.2 / 129.3 | 4.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 35 | Spawn share. 1 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Easy | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 33.3 | 259.3 / 300.0 | 3.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 70 | Spawn share. Timeout. 1 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Easy | 1 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 112.0 / 153.3 | 4.2 |  | 0.0 |  | 2/0.0, 1/100.0, 0/-, 3/0.0 | 36 | Spawn share.  |
| snowfort-courtyard | FFA | 2 | Easy | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 243.6 / 300.0 | 4.0 |  | 0.0 |  | 3/50.0, 3/50.0, 5/50.0, 9/50.0 | 73 | Spawn share. Timeout.  |
| snowfort-courtyard | FFA | 2 | Normal | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 33.3 | 120.6 / 180.0 | 3.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 50 | Spawn share. Timeout.  |
| snowfort-courtyard | FFA | 2 | Normal | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 100.0 | 300.0 / 300.0 | 2.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 119 | Spawn share. Timeout. 1 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Normal | 1 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 66.7 | 180.0 / 180.0 | 2.4 |  | 0.0 |  | 3/0.0, 1/100.0, 4/50.0, 3/66.7 | 64 | Spawn share. Timeout. 1 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Normal | 1 | Standard | 0: 0.0, 1: 66.7 | 33.3 | 100.0 | 300.0 / 300.0 | 2.6 |  | 0.0 |  | 5/0.0, 3/0.0, 7/40.0, 5/50.0 | 120 | Spawn share. Timeout. 2 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Hard | 0 | Quick | 0: 33.3, 1: 33.3 | 33.3 | 33.3 | 177.4 / 180.0 | 2.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 58 | Spawn share. Timeout. 1 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Hard | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 100.0 | 300.0 / 300.0 | 2.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 94 | Spawn share. Timeout. 2 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Hard | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 100.0 | 180.0 / 180.0 | 1.7 |  | 0.0 |  | 5/40.0, 4/0.0, 4/66.7, 6/33.3 | 56 | Spawn share. Timeout. 1 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Hard | 1 | Standard | 0: 33.3, 1: 33.3 | 33.3 | 100.0 | 300.0 / 300.0 | 1.6 |  | 0.0 |  | 6/33.3, 6/25.0, 9/20.0, 10/40.0 | 88 | Spawn share. Timeout. 2 stalled (60s). |
| snowfort-courtyard | FFA | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 33.3 | 109.1 / 180.0 | 3.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 52 | Spawn share. Timeout.  |
| snowfort-courtyard | FFA | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 33.3 | 215.6 / 300.0 | 3.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 90 | Spawn share. Timeout.  |
| snowfort-courtyard | FFA | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 125.8 / 178.1 | 3.3 |  | 0.0 |  | 2/100.0, 1/100.0, 2/0.0, 3/66.7 | 51 | Spawn share.  |
| snowfort-courtyard | FFA | 2 | Mixed | 1 | Standard | 0: 33.3, 1: 33.3 | 33.3 | 33.3 | 218.8 / 300.0 | 3.4 |  | 0.0 |  | 4/25.0, 2/100.0, 5/25.0, 4/25.0 | 86 | Spawn share. Timeout.  |
| snowfort-courtyard | FFA | 3 | Easy | 0 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 80.2 / 98.2 | 8.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 40 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Easy | 0 | Standard | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 171.4 / 184.6 | 8.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 85 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Easy | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 69.8 / 82.7 | 9.2 |  | 0.0 |  | 5/25.0, 1/100.0, 2/50.0, 1/0.0 | 38 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Easy | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 184.8 / 224.9 | 7.8 |  | 0.0 |  | 7/40.0, 4/0.0, 7/40.0, 6/50.0 | 94 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Normal | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 112.2 / 124.9 | 6.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 78 |  |
| snowfort-courtyard | FFA | 3 | Normal | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 254.4 / 278.0 | 6.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 164 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Normal | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 108.1 / 117.0 | 6.3 |  | 0.0 |  | 4/66.7, 2/50.0, 4/33.3, 1/0.0 | 76 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Normal | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 273.3 / 276.8 | 6.2 |  | 0.0 |  | 7/60.0, 5/50.0, 10/50.0, 8/42.9 | 166 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Hard | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 118.1 / 128.4 | 5.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 76 |  |
| snowfort-courtyard | FFA | 3 | Hard | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 33.3 | 263.0 / 300.0 | 5.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 163 | Timeout.  |
| snowfort-courtyard | FFA | 3 | Hard | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 138.4 / 144.4 | 5.5 |  | 0.0 |  | 4/0.0, 2/0.0, 2/50.0, 3/0.0 | 72 |  |
| snowfort-courtyard | FFA | 3 | Hard | 1 | Standard | 0: 0.0, 1: 33.3, 2: 33.3 | 33.3 | 33.3 | 275.4 / 300.0 | 5.6 |  | 0.0 |  | 5/50.0, 3/33.3, 7/20.0, 9/40.0 | 159 | Timeout.  |
| snowfort-courtyard | FFA | 3 | Mixed | 0 | Quick | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 84.2 / 90.4 | 7.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 45 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Mixed | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 179.7 / 179.9 | 7.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 103 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 50.1 / 53.2 | 8.0 |  | 0.0 |  | 5/40.0, 0/-, 0/-, 1/100.0 | 33 | Spawn share.  |
| snowfort-courtyard | FFA | 3 | Mixed | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 145.5 / 200.6 | 7.6 |  | 0.0 |  | 9/40.0, 3/50.0, 5/50.0, 3/66.7 | 95 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Easy | 0 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 81.6 / 87.6 | 9.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 34 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Easy | 0 | Standard | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 167.9 / 207.3 | 10.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 109 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Easy | 1 | Quick | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 70.7 / 74.2 | 9.7 |  | 0.0 |  | 4/25.0, 2/0.0, 4/50.0, 0/- | 33 |  |
| snowfort-courtyard | FFA | 4 | Easy | 1 | Standard | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 144.7 / 208.6 | 10.2 |  | 0.0 |  | 7/20.0, 4/25.0, 11/14.3, 7/40.0 | 104 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Normal | 0 | Quick | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 72.9 / 104.6 | 8.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 61 |  |
| snowfort-courtyard | FFA | 4 | Normal | 0 | Standard | 0: 0.0, 1: 0.0, 2: 66.7, 3: 33.3 | 0.0 | 0.0 | 193.6 / 290.9 | 8.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 166 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Normal | 1 | Quick | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 105.5 / 123.3 | 7.9 |  | 0.0 |  | 6/33.3, 4/25.0, 5/40.0, 6/25.0 | 90 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Normal | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 221.0 / 226.1 | 8.6 |  | 0.0 |  | 9/22.2, 7/28.6, 12/37.5, 7/0.0 | 166 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 61.5 / 123.5 | 8.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 67 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Hard | 0 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 211.5 / 227.8 | 8.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 188 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Hard | 1 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 108.3 / 133.2 | 8.0 |  | 0.0 |  | 6/16.7, 6/16.7, 5/0.0, 3/33.3 | 107 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Hard | 1 | Standard | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 256.7 / 279.2 | 7.8 |  | 0.0 |  | 9/37.5, 12/37.5, 10/20.0, 10/28.6 | 230 |  |
| snowfort-courtyard | FFA | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 82.8 / 91.8 | 9.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 63 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 150.6 / 179.3 | 10.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 131 |  |
| snowfort-courtyard | FFA | 4 | Mixed | 1 | Quick | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 68.5 / 83.6 | 9.3 |  | 0.0 |  | 5/20.0, 2/0.0, 4/25.0, 1/100.0 | 60 | Spawn share.  |
| snowfort-courtyard | FFA | 4 | Mixed | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 147.3 / 154.1 | 10.1 |  | 0.0 |  | 8/16.7, 4/33.3, 6/40.0, 6/66.7 | 122 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Easy | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 14.4 / 28.5 | 5.6 | 71.0, 29.0 | 4.4 |  | 0/-, 0/-, 0/-, 0/- | 2 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Easy | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 40.1 / 52.2 | 6.4 | 65.5, 34.5 | 4.1 |  | 0/-, 0/-, 0/-, 0/- | 7 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Easy | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 14.4 / 28.5 | 5.6 | 71.0, 29.0 | 4.3 |  | 0/-, 1/100.0, 0/-, 0/- | 2 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Easy | 1 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 40.4 / 55.2 | 6.2 | 72.3, 27.7 | 3.5 |  | 0/-, 2/50.0, 2/50.0, 0/- | 6 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Normal | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 29.5 / 40.0 | 3.5 | 55.5, 44.5 | 1.7 |  | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Normal | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 44.1 / 51.7 | 3.2 | 60.2, 39.8 | 1.3 |  | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Normal | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 30.0 / 44.1 | 2.6 | 53.7, 46.3 | 1.9 |  | 1/0.0, 1/100.0, 2/50.0, 0/- | 5 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Normal | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 43.8 / 74.0 | 2.8 | 48.5, 51.5 | 1.2 |  | 2/100.0, 1/100.0, 2/100.0, 0/- | 13 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Hard | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 33.5 / 40.1 | 3.9 | 55.6, 44.4 | 3.8 |  | 0/-, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Hard | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 55.6 / 58.4 | 3.5 | 47.6, 52.4 | 2.7 |  | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Hard | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 35.2 / 40.1 | 3.8 | 57.7, 42.3 | 3.4 |  | 0/-, 2/50.0, 1/100.0, 0/- | 10 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Hard | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 58.4 / 66.5 | 3.0 | 41.7, 58.3 | 1.9 |  | 2/50.0, 2/50.0, 2/100.0, 0/- | 17 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 26.1 / 40.5 | 4.7 | 57.4, 42.6 | 2.9 |  | 0/-, 0/-, 0/-, 0/- | 7 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 39.7 / 53.0 | 4.1 | 60.8, 39.2 | 2.0 |  | 0/-, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 26.1 / 38.3 | 5.5 | 58.2, 41.8 | 3.1 |  | 0/-, 0/-, 2/50.0, 0/- | 6 | Spawn share.  |
| snowfort-courtyard | KotH | 2 | Mixed | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 39.7 / 73.8 | 5.5 | 57.9, 42.1 | 2.0 |  | 3/100.0, 0/-, 2/50.0, 0/- | 11 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Easy | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 33.2 / 67.8 | 11.8 | 42.6, 33.9, 23.5 | 24.1 |  | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Easy | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 67.7 / 82.4 | 11.7 | 41.9, 34.5, 23.6 | 20.8 |  | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Easy | 1 | Quick | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 37.7 / 67.4 | 11.5 | 44.9, 21.0, 34.1 | 26.7 |  | 2/50.0, 2/0.0, 0/-, 0/- | 13 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Easy | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 79.1 / 95.7 | 11.4 | 41.4, 32.0, 26.6 | 23.0 |  | 4/50.0, 3/33.3, 2/50.0, 0/- | 28 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Normal | 0 | Quick | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 36.7 / 38.5 | 7.8 | 55.4, 12.4, 32.1 | 1.0 |  | 0/-, 0/-, 0/-, 0/- | 17 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Normal | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 59.7 / 81.0 | 7.3 | 59.9, 13.0, 27.1 | 0.9 |  | 0/-, 0/-, 0/-, 0/- | 36 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Normal | 1 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 55.3 / 68.3 | 7.3 | 35.1, 24.7, 40.2 | 1.7 |  | 3/33.3, 2/50.0, 2/100.0, 0/- | 27 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Normal | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 79.7 / 129.9 | 7.2 | 29.5, 39.9, 30.6 | 4.0 |  | 5/20.0, 4/25.0, 2/100.0, 3/33.3 | 55 |  |
| snowfort-courtyard | KotH | 3 | Hard | 0 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 51.2 / 52.1 | 6.8 | 34.5, 33.3, 32.2 | 4.7 |  | 0/-, 0/-, 0/-, 0/- | 24 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Hard | 0 | Standard | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 82.4 / 114.1 | 6.3 | 33.5, 24.4, 42.1 | 3.9 |  | 0/-, 0/-, 0/-, 0/- | 52 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Hard | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 37.7 / 52.1 | 7.2 | 29.0, 46.1, 24.9 | 3.1 |  | 1/100.0, 1/0.0, 1/100.0, 0/- | 21 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Hard | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 88.3 / 123.9 | 7.2 | 38.8, 39.6, 21.6 | 9.3 |  | 4/33.3, 2/0.0, 2/50.0, 0/- | 53 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 27.7 / 52.4 | 9.2 | 32.6, 39.9, 27.5 | 1.7 |  | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Mixed | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 81.7 / 102.6 | 9.7 | 35.6, 33.7, 30.7 | 4.6 |  | 0/-, 0/-, 0/-, 0/- | 46 |  |
| snowfort-courtyard | KotH | 3 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 26.8 / 36.2 | 9.5 | 38.8, 51.0, 10.2 | 0.5 |  | 2/50.0, 1/0.0, 2/50.0, 0/- | 19 | Spawn share.  |
| snowfort-courtyard | KotH | 3 | Mixed | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 88.4 / 103.1 | 8.9 | 33.0, 37.2, 29.8 | 7.9 |  | 4/33.3, 3/33.3, 3/33.3, 1/0.0 | 51 |  |
| snowfort-courtyard | KotH | 4 | Easy | 0 | Quick | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 31.8 / 34.7 | 17.0 | 11.1, 11.1, 34.7, 43.1 | 11.6 |  | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Easy | 0 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 57.0 / 78.9 | 17.2 | 14.7, 14.3, 39.8, 31.2 | 8.4 |  | 0/-, 0/-, 0/-, 0/- | 35 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Easy | 1 | Quick | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 26.4 / 44.1 | 17.6 | 23.5, 12.3, 30.6, 33.6 | 9.2 |  | 2/50.0, 2/0.0, 1/0.0, 0/- | 17 |  |
| snowfort-courtyard | KotH | 4 | Easy | 1 | Standard | 0: 0.0, 1: 0.0, 2: 66.7, 3: 33.3 | 0.0 | 0.0 | 89.1 / 93.3 | 18.0 | 20.3, 25.0, 28.4, 26.3 | 11.9 |  | 5/20.0, 4/25.0, 3/66.7, 1/0.0 | 52 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Normal | 0 | Quick | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 35.7 / 73.0 | 11.4 | 16.6, 11.4, 31.0, 41.0 | 4.8 |  | 0/-, 0/-, 0/-, 0/- | 42 |  |
| snowfort-courtyard | KotH | 4 | Normal | 0 | Standard | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 86.3 / 145.4 | 11.6 | 21.9, 8.2, 31.4, 38.5 | 4.3 |  | 0/-, 0/-, 0/-, 0/- | 85 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Normal | 1 | Quick | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 36.6 / 42.2 | 10.1 | 19.6, 32.5, 17.3, 30.6 | 2.9 |  | 5/40.0, 3/33.3, 1/0.0, 1/0.0 | 33 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Normal | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 113.0 / 133.0 | 11.5 | 27.4, 27.2, 25.3, 20.1 | 5.7 |  | 8/0.0, 6/50.0, 3/50.0, 3/33.3 | 95 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 33.3, 3: 66.7 | 0.0 | 0.0 | 55.1 / 66.8 | 10.9 | 16.7, 17.5, 26.6, 39.2 | 5.1 |  | 0/-, 0/-, 0/-, 0/- | 36 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Hard | 0 | Standard | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 92.4 / 125.8 | 11.3 | 28.7, 22.2, 17.1, 32.0 | 3.7 |  | 0/-, 0/-, 0/-, 0/- | 81 |  |
| snowfort-courtyard | KotH | 4 | Hard | 1 | Quick | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 56.0 / 62.3 | 11.7 | 16.3, 28.0, 17.2, 38.4 | 10.3 |  | 3/66.7, 3/0.0, 1/0.0, 0/- | 37 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Hard | 1 | Standard | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 133.9 / 138.8 | 11.0 | 22.4, 25.6, 19.0, 32.9 | 8.9 |  | 4/50.0, 8/16.7, 3/33.3, 5/25.0 | 115 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Mixed | 0 | Quick | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 28.6 / 51.1 | 13.0 | 24.5, 7.4, 35.8, 32.3 | 4.6 |  | 0/-, 0/-, 0/-, 0/- | 25 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Mixed | 0 | Standard | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 122.3 / 129.4 | 15.2 | 26.0, 13.3, 33.9, 26.9 | 5.0 |  | 0/-, 0/-, 0/-, 0/- | 81 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Mixed | 1 | Quick | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 41.3 / 55.5 | 13.1 | 36.1, 11.1, 20.0, 32.7 | 3.3 |  | 3/33.3, 3/66.7, 3/0.0, 0/- | 31 | Spawn share.  |
| snowfort-courtyard | KotH | 4 | Mixed | 1 | Standard | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 93.0 / 119.0 | 13.3 | 28.1, 14.6, 20.7, 36.7 | 6.8 |  | 7/16.7, 7/50.0, 3/0.0, 1/100.0 | 76 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Easy | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 6.6 / 6.6 | 9.1 |  | 0.0 | 6.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Easy | 0 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 6.6 / 6.6 | 9.1 |  | 0.0 | 6.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Easy | 1 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 6.6 / 6.6 | 9.1 |  | 0.0 | 6.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Easy | 1 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 6.6 / 6.6 | 9.1 |  | 0.0 | 6.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Normal | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 9.6 / 9.6 | 6.3 |  | 0.0 | 9.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Normal | 0 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 9.6 / 9.6 | 6.3 |  | 0.0 | 9.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Normal | 1 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 9.6 / 9.6 | 6.3 |  | 0.0 | 9.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Normal | 1 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 9.6 / 9.6 | 6.3 |  | 0.0 | 9.6 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Hard | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 42.0 / 54.5 | 1.5 |  | 0.0 | 42.0 | 0/-, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Hard | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 42.0 / 54.5 | 1.5 |  | 0.0 | 42.0 | 0/-, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Hard | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 57.4 / 87.0 | 1.1 |  | 0.0 | 57.4 | 2/50.0, 0/-, 1/100.0, 0/- | 24 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Hard | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 57.4 / 87.0 | 1.1 |  | 0.0 | 57.4 | 2/50.0, 0/-, 1/100.0, 0/- | 24 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 11.1 / 16.8 | 5.4 |  | 0.0 | 11.1 | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 11.1 / 16.8 | 5.4 |  | 0.0 | 11.1 | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 11.1 / 18.5 | 5.2 |  | 0.0 | 11.1 | 0/-, 1/100.0, 0/-, 0/- | 6 | Spawn share.  |
| snowfort-courtyard | LSS | 2 | Mixed | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 11.1 / 18.5 | 5.2 |  | 0.0 | 11.1 | 0/-, 1/100.0, 0/-, 0/- | 6 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Easy | 0 | Quick | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 14.1 / 14.1 | 8.5 |  | 0.0 | 14.1 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Easy | 0 | Standard | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 14.1 / 14.1 | 8.5 |  | 0.0 | 14.1 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Easy | 1 | Quick | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 14.1 / 18.0 | 7.8 |  | 0.0 | 14.1 | 1/0.0, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Easy | 1 | Standard | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 14.1 / 18.0 | 7.8 |  | 0.0 | 14.1 | 1/0.0, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Normal | 0 | Quick | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 18.2 / 18.2 | 6.6 |  | 0.0 | 18.2 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Normal | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 18.2 / 18.2 | 6.6 |  | 0.0 | 18.2 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Normal | 1 | Quick | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 18.2 / 18.2 | 6.6 |  | 0.0 | 18.2 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Normal | 1 | Standard | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 18.2 / 18.2 | 6.6 |  | 0.0 | 18.2 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 16.1 / 16.1 | 7.4 |  | 0.0 | 16.1 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Hard | 0 | Standard | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 16.1 / 16.1 | 7.4 |  | 0.0 | 16.1 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Hard | 1 | Quick | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 16.1 / 16.1 | 7.4 |  | 0.0 | 16.1 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Hard | 1 | Standard | 0: 0.0, 1: 0.0, 2: 100.0 | 0.0 | 0.0 | 16.1 / 16.1 | 7.4 |  | 0.0 | 16.1 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Mixed | 0 | Quick | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 19.6 / 48.1 | 4.7 |  | 0.0 | 19.6 | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Mixed | 0 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 19.6 / 48.1 | 4.7 |  | 0.0 | 19.6 | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Mixed | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 20.6 / 24.7 | 6.7 |  | 0.0 | 20.6 | 1/0.0, 0/-, 0/-, 1/100.0 | 11 | Spawn share.  |
| snowfort-courtyard | LSS | 3 | Mixed | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 20.6 / 24.7 | 6.7 |  | 0.0 | 20.6 | 1/0.0, 0/-, 0/-, 1/100.0 | 11 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Easy | 0 | Quick | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 31.9 / 77.8 | 3.8 |  | 0.0 | 31.9 | 0/-, 0/-, 0/-, 0/- | 13 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Easy | 0 | Standard | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 31.9 / 77.8 | 3.8 |  | 0.0 | 31.9 | 0/-, 0/-, 0/-, 0/- | 13 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Easy | 1 | Quick | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 32.6 / 50.1 | 5.0 |  | 0.0 | 32.6 | 2/0.0, 1/0.0, 2/100.0, 0/- | 10 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Easy | 1 | Standard | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 32.6 / 50.1 | 5.0 |  | 0.0 | 32.6 | 2/0.0, 1/0.0, 2/100.0, 0/- | 10 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Normal | 0 | Quick | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 21.2 / 25.6 | 7.9 |  | 0.0 | 21.2 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Normal | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 21.2 / 25.6 | 7.9 |  | 0.0 | 21.2 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Normal | 1 | Quick | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 22.0 / 33.5 | 7.0 |  | 0.0 | 22.0 | 1/100.0, 0/-, 1/100.0, 0/- | 17 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Normal | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 22.0 / 33.5 | 7.0 |  | 0.0 | 22.0 | 1/100.0, 0/-, 1/100.0, 0/- | 17 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Hard | 0 | Quick | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 19.2 / 19.2 | 9.4 |  | 0.0 | 19.2 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Hard | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 19.2 / 19.2 | 9.4 |  | 0.0 | 19.2 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Hard | 1 | Quick | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 19.2 / 19.2 | 9.4 |  | 0.0 | 19.2 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Hard | 1 | Standard | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 19.2 / 19.2 | 9.4 |  | 0.0 | 19.2 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 23.8 / 29.9 | 7.2 |  | 0.0 | 23.8 | 0/-, 0/-, 0/-, 0/- | 17 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 23.8 / 29.9 | 7.2 |  | 0.0 | 23.8 | 0/-, 0/-, 0/-, 0/- | 17 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Mixed | 1 | Quick | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 23.8 / 36.2 | 6.7 |  | 0.0 | 23.8 | 1/0.0, 1/100.0, 2/50.0, 0/- | 14 | Spawn share.  |
| snowfort-courtyard | LSS | 4 | Mixed | 1 | Standard | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 23.8 / 36.2 | 6.7 |  | 0.0 | 23.8 | 1/0.0, 1/100.0, 2/50.0, 0/- | 14 | Spawn share.  |
| split-ridge | FFA | 2 | Easy | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 116.0 / 151.0 | 3.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 36 | Spawn share.  |
| split-ridge | FFA | 2 | Easy | 0 | Standard | 0: 0.0, 1: 66.7 | 33.3 | 33.3 | 267.0 / 300.0 | 3.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 68 | Spawn share. Timeout.  |
| split-ridge | FFA | 2 | Easy | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 143.0 / 172.9 | 3.6 |  | 0.0 |  | 2/50.0, 2/100.0, 2/50.0, 3/66.7 | 37 | Spawn share. 1 stalled (60s). |
| split-ridge | FFA | 2 | Easy | 1 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 33.3 | 289.3 / 300.0 | 3.2 |  | 0.0 |  | 4/33.3, 3/50.0, 4/100.0, 3/33.3 | 54 | Spawn share. Timeout. 1 stalled (60s). |
| split-ridge | FFA | 2 | Normal | 0 | Quick | 0: 66.7, 1: 0.0 | 33.3 | 33.3 | 177.5 / 180.0 | 2.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 59 | Spawn share. Timeout.  |
| split-ridge | FFA | 2 | Normal | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 100.0 | 300.0 / 300.0 | 2.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 102 | Spawn share. Timeout. 2 stalled (60s). |
| split-ridge | FFA | 2 | Normal | 1 | Quick | 0: 33.3, 1: 0.0 | 66.7 | 66.7 | 180.0 / 180.0 | 2.8 |  | 0.0 |  | 3/0.0, 2/0.0, 1/0.0, 4/33.3 | 56 | Spawn share. Timeout.  |
| split-ridge | FFA | 2 | Normal | 1 | Standard | 0: 33.3, 1: 33.3 | 33.3 | 100.0 | 300.0 / 300.0 | 2.8 |  | 0.0 |  | 5/0.0, 4/25.0, 3/100.0, 5/33.3 | 101 | Spawn share. Timeout.  |
| split-ridge | FFA | 2 | Hard | 0 | Quick | 0: 0.0, 1: 66.7 | 33.3 | 100.0 | 180.0 / 180.0 | 1.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 43 | Spawn share. Timeout. 3 stalled (60s). |
| split-ridge | FFA | 2 | Hard | 0 | Standard | 0: 0.0, 1: 66.7 | 33.3 | 100.0 | 300.0 / 300.0 | 1.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 57 | Spawn share. Timeout. 3 stalled (60s). |
| split-ridge | FFA | 2 | Hard | 1 | Quick | 0: 0.0, 1: 66.7 | 33.3 | 100.0 | 180.0 / 180.0 | 1.6 |  | 0.0 |  | 0/-, 3/0.0, 3/33.3, 1/0.0 | 48 | Spawn share. Timeout. 2 stalled (60s). |
| split-ridge | FFA | 2 | Hard | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 100.0 | 300.0 / 300.0 | 1.5 |  | 0.0 |  | 0/-, 4/33.3, 5/66.7, 2/0.0 | 78 | Spawn share. Timeout. 3 stalled (60s). |
| split-ridge | FFA | 2 | Mixed | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 71.4 / 136.8 | 4.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 28 | Spawn share.  |
| split-ridge | FFA | 2 | Mixed | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 198.7 / 300.0 | 3.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 76 | Spawn share. Timeout.  |
| split-ridge | FFA | 2 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 81.3 / 137.5 | 4.3 |  | 0.0 |  | 0/-, 0/-, 1/100.0, 1/100.0 | 32 | Spawn share.  |
| split-ridge | FFA | 2 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 250.6 / 300.0 | 3.7 |  | 0.0 |  | 1/0.0, 2/0.0, 4/33.3, 5/66.7 | 84 | Spawn share. Timeout.  |
| split-ridge | FFA | 3 | Easy | 0 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 80.3 / 84.9 | 7.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 45 | Spawn share.  |
| split-ridge | FFA | 3 | Easy | 0 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 194.8 / 211.1 | 7.8 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 96 | Spawn share.  |
| split-ridge | FFA | 3 | Easy | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 85.4 / 103.0 | 7.6 |  | 0.0 |  | 2/50.0, 2/0.0, 3/33.3, 1/100.0 | 46 | Spawn share.  |
| split-ridge | FFA | 3 | Easy | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 180.7 / 207.6 | 7.5 |  | 0.0 |  | 4/0.0, 5/40.0, 6/20.0, 4/33.3 | 85 |  |
| split-ridge | FFA | 3 | Normal | 0 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 85.6 / 90.6 | 7.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 44 | Spawn share.  |
| split-ridge | FFA | 3 | Normal | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 228.8 / 268.4 | 6.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 137 |  |
| split-ridge | FFA | 3 | Normal | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 86.1 / 112.2 | 6.0 |  | 0.0 |  | 4/66.7, 3/0.0, 2/0.0, 4/0.0 | 58 |  |
| split-ridge | FFA | 3 | Normal | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 192.2 / 207.0 | 5.5 |  | 0.0 |  | 6/40.0, 5/0.0, 6/20.0, 8/20.0 | 124 |  |
| split-ridge | FFA | 3 | Hard | 0 | Quick | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 134.3 / 146.0 | 5.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 71 | Spawn share.  |
| split-ridge | FFA | 3 | Hard | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 288.5 / 294.7 | 5.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 165 |  |
| split-ridge | FFA | 3 | Hard | 1 | Quick | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 76.2 / 142.4 | 5.3 |  | 0.0 |  | 4/0.0, 3/33.3, 1/100.0, 1/0.0 | 57 | Spawn share.  |
| split-ridge | FFA | 3 | Hard | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 271.1 / 297.6 | 5.1 |  | 0.0 |  | 6/0.0, 6/40.0, 9/42.9, 5/0.0 | 138 | Spawn share.  |
| split-ridge | FFA | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 84.9 / 94.5 | 6.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 54 | Spawn share.  |
| split-ridge | FFA | 3 | Mixed | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 194.1 / 218.8 | 6.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 122 | Spawn share.  |
| split-ridge | FFA | 3 | Mixed | 1 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 79.2 / 91.7 | 6.4 |  | 0.0 |  | 2/0.0, 3/33.3, 0/-, 1/0.0 | 50 | Spawn share.  |
| split-ridge | FFA | 3 | Mixed | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 148.3 / 165.8 | 7.1 |  | 0.0 |  | 2/0.0, 5/25.0, 1/100.0, 4/0.0 | 89 | Spawn share.  |
| split-ridge | FFA | 4 | Easy | 0 | Quick | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 72.2 / 81.7 | 10.8 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 47 | Spawn share.  |
| split-ridge | FFA | 4 | Easy | 0 | Standard | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 147.1 / 152.7 | 11.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 103 | Spawn share.  |
| split-ridge | FFA | 4 | Easy | 1 | Quick | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 81.6 / 99.8 | 10.3 |  | 0.0 |  | 4/25.0, 5/25.0, 3/33.3, 2/0.0 | 63 |  |
| split-ridge | FFA | 4 | Easy | 1 | Standard | 0: 0.0, 1: 0.0, 2: 66.7, 3: 33.3 | 0.0 | 0.0 | 171.3 / 193.1 | 10.6 |  | 0.0 |  | 6/20.0, 9/16.7, 8/42.9, 8/33.3 | 126 | Spawn share.  |
| split-ridge | FFA | 4 | Normal | 0 | Quick | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 81.1 / 84.7 | 9.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 79 | Spawn share.  |
| split-ridge | FFA | 4 | Normal | 0 | Standard | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 180.7 / 191.2 | 8.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 161 | Spawn share.  |
| split-ridge | FFA | 4 | Normal | 1 | Quick | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 86.0 / 108.0 | 8.8 |  | 0.0 |  | 5/20.0, 3/33.3, 3/33.3, 4/33.3 | 84 |  |
| split-ridge | FFA | 4 | Normal | 1 | Standard | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 183.3 / 199.8 | 8.8 |  | 0.0 |  | 7/28.6, 9/28.6, 6/20.0, 11/16.7 | 161 |  |
| split-ridge | FFA | 4 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 84.7 / 90.6 | 8.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 73 | Spawn share.  |
| split-ridge | FFA | 4 | Hard | 0 | Standard | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 250.7 / 266.2 | 8.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 206 |  |
| split-ridge | FFA | 4 | Hard | 1 | Quick | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 102.7 / 109.6 | 8.1 |  | 0.0 |  | 4/66.7, 2/0.0, 3/0.0, 5/50.0 | 82 |  |
| split-ridge | FFA | 4 | Hard | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 230.6 / 251.7 | 7.9 |  | 0.0 |  | 7/25.0, 9/33.3, 9/37.5, 13/33.3 | 219 | Spawn share.  |
| split-ridge | FFA | 4 | Mixed | 0 | Quick | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 82.9 / 119.0 | 9.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 69 |  |
| split-ridge | FFA | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 163.2 / 273.3 | 9.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 164 | Spawn share.  |
| split-ridge | FFA | 4 | Mixed | 1 | Quick | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 91.4 / 93.8 | 10.3 |  | 0.0 |  | 3/33.3, 4/25.0, 5/0.0, 4/25.0 | 76 | Spawn share.  |
| split-ridge | FFA | 4 | Mixed | 1 | Standard | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 154.4 / 190.0 | 10.2 |  | 0.0 |  | 6/25.0, 8/50.0, 7/16.7, 9/28.6 | 134 | Spawn share.  |
| split-ridge | KotH | 2 | Easy | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 22.7 / 28.4 | 6.7 | 73.0, 27.0 | 3.7 |  | 0/-, 0/-, 0/-, 0/- | 4 | Spawn share.  |
| split-ridge | KotH | 2 | Easy | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 50.9 / 55.5 | 6.0 | 62.0, 38.0 | 3.1 |  | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| split-ridge | KotH | 2 | Easy | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 22.7 / 27.8 | 6.0 | 51.8, 48.2 | 2.7 |  | 1/0.0, 0/-, 0/-, 1/0.0 | 4 | Spawn share.  |
| split-ridge | KotH | 2 | Easy | 1 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 44.7 / 66.1 | 5.8 | 56.8, 43.2 | 2.2 |  | 3/100.0, 0/-, 1/100.0, 1/0.0 | 13 | Spawn share.  |
| split-ridge | KotH | 2 | Normal | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 25.6 / 42.7 | 5.8 | 52.0, 48.0 | 6.0 |  | 0/-, 0/-, 0/-, 0/- | 4 | Spawn share.  |
| split-ridge | KotH | 2 | Normal | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 78.3 / 84.6 | 4.2 | 57.2, 42.8 | 5.4 |  | 0/-, 0/-, 0/-, 0/- | 21 | Spawn share.  |
| split-ridge | KotH | 2 | Normal | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 32.5 / 50.4 | 6.2 | 62.0, 38.0 | 4.9 |  | 2/100.0, 1/0.0, 1/0.0, 1/0.0 | 7 | Spawn share.  |
| split-ridge | KotH | 2 | Normal | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 59.8 / 68.8 | 4.5 | 48.7, 51.3 | 3.0 |  | 3/100.0, 1/0.0, 2/0.0, 1/0.0 | 14 | Spawn share.  |
| split-ridge | KotH | 2 | Hard | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 41.2 / 49.5 | 3.4 | 31.1, 68.9 | 8.9 |  | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| split-ridge | KotH | 2 | Hard | 0 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 53.7 / 85.7 | 3.0 | 24.3, 75.7 | 6.0 |  | 0/-, 0/-, 0/-, 0/- | 13 | Spawn share.  |
| split-ridge | KotH | 2 | Hard | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 49.4 / 50.7 | 3.7 | 40.2, 59.8 | 8.3 |  | 2/0.0, 0/-, 1/0.0, 0/- | 11 | Spawn share.  |
| split-ridge | KotH | 2 | Hard | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 83.0 / 116.1 | 3.2 | 34.3, 65.7 | 9.7 |  | 4/50.0, 1/100.0, 1/0.0, 0/- | 29 | Spawn share.  |
| split-ridge | KotH | 2 | Mixed | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 21.0 / 26.3 | 3.0 | 77.1, 22.9 | 4.1 |  | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| split-ridge | KotH | 2 | Mixed | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 42.5 / 51.9 | 4.0 | 69.9, 30.1 | 3.0 |  | 0/-, 0/-, 0/-, 0/- | 16 | Spawn share.  |
| split-ridge | KotH | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 21.0 / 26.7 | 4.0 | 71.6, 28.4 | 4.0 |  | 0/-, 0/-, 0/-, 1/0.0 | 5 | Spawn share.  |
| split-ridge | KotH | 2 | Mixed | 1 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 51.9 / 52.4 | 3.7 | 65.7, 34.3 | 2.8 |  | 1/100.0, 0/-, 1/0.0, 1/100.0 | 18 | Spawn share.  |
| split-ridge | KotH | 3 | Easy | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 34.0 / 39.1 | 9.6 | 37.6, 50.9, 11.5 | 20.2 |  | 0/-, 0/-, 0/-, 0/- | 10 | Spawn share.  |
| split-ridge | KotH | 3 | Easy | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 52.2 / 84.2 | 10.3 | 30.0, 45.2, 24.8 | 13.5 |  | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share.  |
| split-ridge | KotH | 3 | Easy | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 39.1 / 58.7 | 9.6 | 37.9, 38.6, 23.5 | 16.9 |  | 2/0.0, 0/-, 0/-, 1/0.0 | 13 | Spawn share.  |
| split-ridge | KotH | 3 | Easy | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 82.6 / 86.7 | 10.8 | 29.0, 40.3, 30.7 | 13.1 |  | 6/50.0, 1/100.0, 2/0.0, 1/100.0 | 26 | Spawn share.  |
| split-ridge | KotH | 3 | Normal | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 42.3 / 58.6 | 6.4 | 23.1, 40.1, 36.9 | 7.7 |  | 0/-, 0/-, 0/-, 0/- | 27 | Spawn share.  |
| split-ridge | KotH | 3 | Normal | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 83.0 / 107.1 | 6.9 | 32.4, 36.9, 30.7 | 5.2 |  | 0/-, 0/-, 0/-, 0/- | 52 | Spawn share.  |
| split-ridge | KotH | 3 | Normal | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 42.3 / 58.3 | 6.4 | 15.2, 47.6, 37.2 | 9.0 |  | 2/0.0, 1/0.0, 1/0.0, 1/100.0 | 28 | Spawn share.  |
| split-ridge | KotH | 3 | Normal | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 84.9 / 100.2 | 6.4 | 37.6, 28.6, 33.7 | 5.3 |  | 5/50.0, 4/25.0, 3/33.3, 2/0.0 | 52 | Spawn share.  |
| split-ridge | KotH | 3 | Hard | 0 | Quick | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 29.2 / 38.4 | 6.0 | 54.2, 21.5, 24.3 | 2.7 |  | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| split-ridge | KotH | 3 | Hard | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 109.9 / 121.6 | 7.0 | 42.3, 33.4, 24.3 | 2.0 |  | 0/-, 0/-, 0/-, 0/- | 66 | Spawn share.  |
| split-ridge | KotH | 3 | Hard | 1 | Quick | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 39.0 / 40.9 | 4.5 | 23.3, 33.1, 43.6 | 7.0 |  | 2/50.0, 1/0.0, 0/-, 1/100.0 | 14 | Spawn share.  |
| split-ridge | KotH | 3 | Hard | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 101.7 / 108.6 | 7.0 | 27.2, 37.7, 35.1 | 4.5 |  | 5/50.0, 5/25.0, 3/33.3, 1/0.0 | 51 | Spawn share.  |
| split-ridge | KotH | 3 | Mixed | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 25.5 / 30.0 | 7.8 | 33.5, 28.8, 37.7 | 4.7 |  | 0/-, 0/-, 0/-, 0/- | 12 |  |
| split-ridge | KotH | 3 | Mixed | 0 | Standard | 0: 66.7, 1: 0.0, 2: 33.3 | 0.0 | 0.0 | 66.4 / 104.9 | 8.9 | 47.6, 18.8, 33.5 | 4.5 |  | 0/-, 0/-, 0/-, 0/- | 45 | Spawn share.  |
| split-ridge | KotH | 3 | Mixed | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 25.5 / 29.2 | 7.9 | 33.5, 28.8, 37.7 | 2.6 |  | 0/-, 0/-, 0/-, 1/100.0 | 11 |  |
| split-ridge | KotH | 3 | Mixed | 1 | Standard | 0: 33.3, 1: 0.0, 2: 66.7 | 0.0 | 0.0 | 74.4 / 98.6 | 8.4 | 33.9, 29.1, 37.0 | 3.6 |  | 2/0.0, 2/50.0, 5/25.0, 2/0.0 | 45 | Spawn share.  |
| split-ridge | KotH | 4 | Easy | 0 | Quick | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 38.5 / 66.5 | 16.2 | 19.6, 21.9, 30.9, 27.6 | 20.6 |  | 0/-, 0/-, 0/-, 0/- | 26 |  |
| split-ridge | KotH | 4 | Easy | 0 | Standard | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 81.7 / 111.7 | 15.7 | 12.1, 26.8, 33.8, 27.4 | 20.5 |  | 0/-, 0/-, 0/-, 0/- | 46 |  |
| split-ridge | KotH | 4 | Easy | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 41.0 / 65.9 | 15.0 | 32.9, 18.7, 31.2, 17.2 | 25.3 |  | 3/66.7, 1/0.0, 2/100.0, 1/100.0 | 25 |  |
| split-ridge | KotH | 4 | Easy | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 98.5 / 116.7 | 16.7 | 25.9, 22.3, 34.1, 17.8 | 18.9 |  | 6/60.0, 7/16.7, 2/100.0, 3/33.3 | 50 |  |
| split-ridge | KotH | 4 | Normal | 0 | Quick | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 51.2 / 87.7 | 11.7 | 21.4, 30.4, 14.0, 34.1 | 2.4 |  | 0/-, 0/-, 0/-, 0/- | 46 | Spawn share.  |
| split-ridge | KotH | 4 | Normal | 0 | Standard | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 140.5 / 168.2 | 12.4 | 27.1, 30.2, 15.3, 27.4 | 5.6 |  | 0/-, 0/-, 0/-, 0/- | 102 |  |
| split-ridge | KotH | 4 | Normal | 1 | Quick | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 57.5 / 61.7 | 10.4 | 23.7, 27.6, 16.2, 32.5 | 1.6 |  | 3/33.3, 0/-, 5/20.0, 1/0.0 | 42 | Spawn share.  |
| split-ridge | KotH | 4 | Normal | 1 | Standard | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 114.0 / 125.3 | 11.5 | 24.2, 21.9, 23.5, 30.4 | 4.0 |  | 5/40.0, 3/0.0, 7/14.3, 3/0.0 | 83 | Spawn share.  |
| split-ridge | KotH | 4 | Hard | 0 | Quick | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 39.3 / 69.0 | 7.9 | 15.1, 27.1, 22.4, 35.4 | 2.5 |  | 0/-, 0/-, 0/-, 0/- | 40 |  |
| split-ridge | KotH | 4 | Hard | 0 | Standard | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 123.9 / 155.1 | 11.1 | 22.0, 26.4, 30.3, 21.3 | 2.8 |  | 0/-, 0/-, 0/-, 0/- | 113 |  |
| split-ridge | KotH | 4 | Hard | 1 | Quick | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 40.5 / 40.9 | 8.0 | 24.7, 14.5, 10.1, 50.7 | 2.9 |  | 4/25.0, 1/0.0, 2/50.0, 1/100.0 | 33 | Spawn share.  |
| split-ridge | KotH | 4 | Hard | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 113.8 / 127.3 | 9.9 | 30.5, 16.0, 15.7, 37.8 | 3.7 |  | 5/0.0, 4/33.3, 4/25.0, 2/0.0 | 78 | Spawn share.  |
| split-ridge | KotH | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 52.8 / 59.3 | 15.3 | 22.0, 27.9, 26.8, 23.3 | 4.5 |  | 0/-, 0/-, 0/-, 0/- | 36 |  |
| split-ridge | KotH | 4 | Mixed | 0 | Standard | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 129.4 / 134.3 | 14.7 | 24.0, 21.7, 24.0, 30.2 | 8.6 |  | 0/-, 0/-, 0/-, 0/- | 86 |  |
| split-ridge | KotH | 4 | Mixed | 1 | Quick | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 46.6 / 68.7 | 14.7 | 15.6, 29.0, 27.4, 27.9 | 6.0 |  | 3/33.3, 2/0.0, 2/0.0, 1/0.0 | 36 | Spawn share.  |
| split-ridge | KotH | 4 | Mixed | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 97.6 / 116.1 | 14.5 | 14.7, 32.6, 28.3, 24.3 | 5.7 |  | 3/0.0, 3/0.0, 4/25.0, 2/50.0 | 67 | Spawn share.  |
| split-ridge | LSS | 2 | Easy | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 18.6 / 18.6 | 3.2 |  | 0.0 | 18.6 | 0/-, 0/-, 0/-, 0/- | 0 | Spawn share.  |
| split-ridge | LSS | 2 | Easy | 0 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 18.6 / 18.6 | 3.2 |  | 0.0 | 18.6 | 0/-, 0/-, 0/-, 0/- | 0 | Spawn share.  |
| split-ridge | LSS | 2 | Easy | 1 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 18.6 / 18.8 | 3.2 |  | 0.0 | 18.6 | 0/-, 1/100.0, 0/-, 0/- | 1 | Spawn share.  |
| split-ridge | LSS | 2 | Easy | 1 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 18.6 / 18.8 | 3.2 |  | 0.0 | 18.6 | 0/-, 1/100.0, 0/-, 0/- | 1 | Spawn share.  |
| split-ridge | LSS | 2 | Normal | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 30.7 / 35.2 | 1.9 |  | 0.0 | 30.7 | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| split-ridge | LSS | 2 | Normal | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 30.7 / 35.2 | 1.9 |  | 0.0 | 30.7 | 0/-, 0/-, 0/-, 0/- | 14 | Spawn share.  |
| split-ridge | LSS | 2 | Normal | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 30.7 / 40.9 | 1.8 |  | 0.0 | 30.7 | 1/100.0, 1/100.0, 0/-, 0/- | 14 | Spawn share.  |
| split-ridge | LSS | 2 | Normal | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 30.7 / 40.9 | 1.8 |  | 0.0 | 30.7 | 1/100.0, 1/100.0, 0/-, 0/- | 14 | Spawn share.  |
| split-ridge | LSS | 2 | Hard | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 50.1 / 69.6 | 1.1 |  | 0.0 | 50.1 | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| split-ridge | LSS | 2 | Hard | 0 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 50.1 / 69.6 | 1.1 |  | 0.0 | 50.1 | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| split-ridge | LSS | 2 | Hard | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 40.3 / 50.1 | 1.5 |  | 0.0 | 40.3 | 0/-, 1/0.0, 0/-, 0/- | 7 | Spawn share.  |
| split-ridge | LSS | 2 | Hard | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 40.3 / 50.1 | 1.5 |  | 0.0 | 40.3 | 0/-, 1/0.0, 0/-, 0/- | 7 | Spawn share.  |
| split-ridge | LSS | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 10.6 / 12.4 | 6.6 |  | 0.0 | 10.6 | 0/-, 0/-, 0/-, 0/- | 1 | Spawn share.  |
| split-ridge | LSS | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 10.6 / 12.4 | 6.6 |  | 0.0 | 10.6 | 0/-, 0/-, 0/-, 0/- | 1 | Spawn share.  |
| split-ridge | LSS | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 10.6 / 12.4 | 6.6 |  | 0.0 | 10.6 | 0/-, 0/-, 0/-, 0/- | 1 | Spawn share.  |
| split-ridge | LSS | 2 | Mixed | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 10.6 / 12.4 | 6.6 |  | 0.0 | 10.6 | 0/-, 0/-, 0/-, 0/- | 1 | Spawn share.  |
| split-ridge | LSS | 3 | Easy | 0 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 32.4 / 32.9 | 3.9 |  | 0.0 | 32.4 | 0/-, 0/-, 0/-, 0/- | 16 | Spawn share.  |
| split-ridge | LSS | 3 | Easy | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 32.4 / 32.9 | 3.9 |  | 0.0 | 32.4 | 0/-, 0/-, 0/-, 0/- | 16 | Spawn share.  |
| split-ridge | LSS | 3 | Easy | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 27.1 / 32.4 | 4.5 |  | 0.0 | 27.1 | 0/-, 0/-, 0/-, 1/0.0 | 14 | Spawn share.  |
| split-ridge | LSS | 3 | Easy | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 27.1 / 32.4 | 4.5 |  | 0.0 | 27.1 | 0/-, 0/-, 0/-, 1/0.0 | 14 | Spawn share.  |
| split-ridge | LSS | 3 | Normal | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 21.7 / 21.7 | 5.5 |  | 0.0 | 21.7 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| split-ridge | LSS | 3 | Normal | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 21.7 / 21.7 | 5.5 |  | 0.0 | 21.7 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| split-ridge | LSS | 3 | Normal | 1 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 21.7 / 21.7 | 5.5 |  | 0.0 | 21.7 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| split-ridge | LSS | 3 | Normal | 1 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 21.7 / 21.7 | 5.5 |  | 0.0 | 21.7 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| split-ridge | LSS | 3 | Hard | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 13.7 / 13.7 | 8.8 |  | 0.0 | 13.7 | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| split-ridge | LSS | 3 | Hard | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 13.7 / 13.7 | 8.8 |  | 0.0 | 13.7 | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| split-ridge | LSS | 3 | Hard | 1 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 13.7 / 13.7 | 8.8 |  | 0.0 | 13.7 | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| split-ridge | LSS | 3 | Hard | 1 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 13.7 / 13.7 | 8.8 |  | 0.0 | 13.7 | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| split-ridge | LSS | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 9.0 / 18.9 | 10.1 |  | 0.0 | 9.0 | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| split-ridge | LSS | 3 | Mixed | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 9.0 / 18.9 | 10.1 |  | 0.0 | 9.0 | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| split-ridge | LSS | 3 | Mixed | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 9.0 / 18.9 | 10.1 |  | 0.0 | 9.0 | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| split-ridge | LSS | 3 | Mixed | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 9.0 / 18.9 | 10.1 |  | 0.0 | 9.0 | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| split-ridge | LSS | 4 | Easy | 0 | Quick | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 17.8 / 17.8 | 10.1 |  | 0.0 | 17.8 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| split-ridge | LSS | 4 | Easy | 0 | Standard | 0: 0.0, 1: 0.0, 2: 0.0, 3: 100.0 | 0.0 | 0.0 | 17.8 / 17.8 | 10.1 |  | 0.0 | 17.8 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| split-ridge | LSS | 4 | Easy | 1 | Quick | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 17.8 / 17.8 | 10.7 |  | 0.0 | 17.8 | 0/-, 1/100.0, 0/-, 0/- | 14 | Spawn share.  |
| split-ridge | LSS | 4 | Easy | 1 | Standard | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 17.8 / 17.8 | 10.7 |  | 0.0 | 17.8 | 0/-, 1/100.0, 0/-, 0/- | 14 | Spawn share.  |
| split-ridge | LSS | 4 | Normal | 0 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 44.2 / 48.6 | 4.1 |  | 0.0 | 44.2 | 0/-, 0/-, 0/-, 0/- | 31 | Spawn share.  |
| split-ridge | LSS | 4 | Normal | 0 | Standard | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 44.2 / 48.6 | 4.1 |  | 0.0 | 44.2 | 0/-, 0/-, 0/-, 0/- | 31 | Spawn share.  |
| split-ridge | LSS | 4 | Normal | 1 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 39.0 / 44.2 | 4.8 |  | 0.0 | 39.0 | 0/-, 1/0.0, 0/-, 0/- | 25 | Spawn share.  |
| split-ridge | LSS | 4 | Normal | 1 | Standard | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 39.0 / 44.2 | 4.8 |  | 0.0 | 39.0 | 0/-, 1/0.0, 0/-, 0/- | 25 | Spawn share.  |
| split-ridge | LSS | 4 | Hard | 0 | Quick | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 15.6 / 15.6 | 11.5 |  | 0.0 | 15.6 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| split-ridge | LSS | 4 | Hard | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 15.6 / 15.6 | 11.5 |  | 0.0 | 15.6 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| split-ridge | LSS | 4 | Hard | 1 | Quick | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 15.6 / 15.6 | 11.5 |  | 0.0 | 15.6 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| split-ridge | LSS | 4 | Hard | 1 | Standard | 0: 100.0, 1: 0.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 15.6 / 15.6 | 11.5 |  | 0.0 | 15.6 | 0/-, 0/-, 0/-, 0/- | 15 | Spawn share.  |
| split-ridge | LSS | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 25.7 / 95.8 | 4.1 |  | 0.0 | 25.7 | 0/-, 0/-, 0/-, 0/- | 32 | Spawn share.  |
| split-ridge | LSS | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 25.7 / 95.8 | 4.1 |  | 0.0 | 25.7 | 0/-, 0/-, 0/-, 0/- | 32 | Spawn share.  |
| split-ridge | LSS | 4 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 25.7 / 39.5 | 7.3 |  | 0.0 | 25.7 | 1/0.0, 0/-, 0/-, 0/- | 22 | Spawn share.  |
| split-ridge | LSS | 4 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 25.7 / 39.5 | 7.3 |  | 0.0 | 25.7 | 1/0.0, 0/-, 0/-, 0/- | 22 | Spawn share.  |
| polar-loop | FFA | 2 | Easy | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 149.8 / 162.9 | 3.2 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 41 | Spawn share.  |
| polar-loop | FFA | 2 | Easy | 0 | Standard | 0: 0.0, 1: 33.3 | 66.7 | 100.0 | 300.0 / 300.0 | 2.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 73 | Spawn share. Timeout. 1 stalled (60s). |
| polar-loop | FFA | 2 | Easy | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 162.2 / 170.2 | 3.4 |  | 0.0 |  | 2/50.0, 5/60.0, 2/0.0, 7/50.0 | 52 | Spawn share.  |
| polar-loop | FFA | 2 | Easy | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 66.7 | 300.0 / 300.0 | 3.5 |  | 0.0 |  | 3/66.7, 10/60.0, 3/33.3, 9/50.0 | 87 | Spawn share. Timeout.  |
| polar-loop | FFA | 2 | Normal | 0 | Quick | 0: 0.0, 1: 66.7 | 33.3 | 66.7 | 180.0 / 180.0 | 2.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 56 | Spawn share. Timeout.  |
| polar-loop | FFA | 2 | Normal | 0 | Standard | 0: 33.3, 1: 33.3 | 33.3 | 100.0 | 300.0 / 300.0 | 2.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 90 | Spawn share. Timeout. 2 stalled (60s). |
| polar-loop | FFA | 2 | Normal | 1 | Quick | 0: 33.3, 1: 0.0 | 66.7 | 100.0 | 180.0 / 180.0 | 1.7 |  | 0.0 |  | 2/0.0, 6/33.3, 4/0.0, 1/0.0 | 51 | Spawn share. Timeout. 1 stalled (60s). |
| polar-loop | FFA | 2 | Normal | 1 | Standard | 0: 33.3, 1: 33.3 | 33.3 | 100.0 | 300.0 / 300.0 | 1.8 |  | 0.0 |  | 3/33.3, 7/33.3, 7/50.0, 3/66.7 | 88 | Spawn share. Timeout. 1 stalled (60s). |
| polar-loop | FFA | 2 | Hard | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 100.0 | 180.0 / 180.0 | 1.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share. Timeout. 3 stalled (60s). |
| polar-loop | FFA | 2 | Hard | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 100.0 | 300.0 / 300.0 | 0.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 26 | Spawn share. Timeout. 3 stalled (60s). |
| polar-loop | FFA | 2 | Hard | 1 | Quick | 0: 0.0, 1: 0.0 | 100.0 | 100.0 | 180.0 / 180.0 | 0.9 |  | 0.0 |  | 4/0.0, 0/-, 1/0.0, 1/0.0 | 22 | Spawn share. Timeout. 3 stalled (60s). |
| polar-loop | FFA | 2 | Hard | 1 | Standard | 0: 33.3, 1: 33.3 | 33.3 | 100.0 | 300.0 / 300.0 | 1.1 |  | 0.0 |  | 5/50.0, 0/-, 3/33.3, 1/100.0 | 42 | Spawn share. Timeout. 3 stalled (60s). |
| polar-loop | FFA | 2 | Mixed | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 104.6 / 131.0 | 3.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 43 | Spawn share.  |
| polar-loop | FFA | 2 | Mixed | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 244.6 / 300.0 | 3.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 95 | Spawn share. Timeout.  |
| polar-loop | FFA | 2 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 127.2 / 171.3 | 2.9 |  | 0.0 |  | 3/100.0, 3/50.0, 3/0.0, 2/50.0 | 46 | Spawn share.  |
| polar-loop | FFA | 2 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 33.3 | 233.7 / 300.0 | 2.9 |  | 0.0 |  | 3/100.0, 4/50.0, 7/40.0, 4/50.0 | 85 | Spawn share. Timeout.  |
| polar-loop | FFA | 3 | Easy | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 70.2 / 80.0 | 8.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 33 |  |
| polar-loop | FFA | 3 | Easy | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 166.9 / 189.2 | 7.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 74 |  |
| polar-loop | FFA | 3 | Easy | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 87.9 / 90.8 | 7.0 |  | 0.0 |  | 2/0.0, 3/33.3, 1/0.0, 1/0.0 | 40 | Spawn share.  |
| polar-loop | FFA | 3 | Easy | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 194.9 / 201.9 | 7.3 |  | 0.0 |  | 3/0.0, 5/20.0, 6/33.3, 5/33.3 | 87 | Spawn share.  |
| polar-loop | FFA | 3 | Normal | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 108.5 / 115.8 | 5.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 62 | Spawn share.  |
| polar-loop | FFA | 3 | Normal | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 253.2 / 295.7 | 5.6 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 151 | Spawn share.  |
| polar-loop | FFA | 3 | Normal | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 104.0 / 117.5 | 5.7 |  | 0.0 |  | 5/0.0, 2/50.0, 3/33.3, 1/0.0 | 72 | Spawn share.  |
| polar-loop | FFA | 3 | Normal | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 247.0 / 259.2 | 5.8 |  | 0.0 |  | 7/20.0, 8/28.6, 8/42.9, 7/0.0 | 160 | Spawn share.  |
| polar-loop | FFA | 3 | Hard | 0 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 96.6 / 126.3 | 5.5 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 70 | Spawn share.  |
| polar-loop | FFA | 3 | Hard | 0 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 198.8 / 232.1 | 5.8 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 131 | Spawn share.  |
| polar-loop | FFA | 3 | Hard | 1 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 106.7 / 118.5 | 5.9 |  | 0.0 |  | 5/25.0, 2/50.0, 3/0.0, 0/- | 67 | Spawn share.  |
| polar-loop | FFA | 3 | Hard | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 255.7 / 260.9 | 5.6 |  | 0.0 |  | 6/25.0, 11/16.7, 9/33.3, 4/0.0 | 142 |  |
| polar-loop | FFA | 3 | Mixed | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 63.7 / 125.4 | 6.9 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 44 |  |
| polar-loop | FFA | 3 | Mixed | 0 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 165.2 / 188.3 | 7.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 87 | Spawn share.  |
| polar-loop | FFA | 3 | Mixed | 1 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 55.0 / 95.3 | 8.6 |  | 0.0 |  | 5/50.0, 1/0.0, 0/-, 0/- | 41 | Spawn share.  |
| polar-loop | FFA | 3 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 145.1 / 157.6 | 7.7 |  | 0.0 |  | 6/50.0, 4/50.0, 3/0.0, 4/33.3 | 82 | Spawn share.  |
| polar-loop | FFA | 4 | Easy | 0 | Quick | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 69.7 / 78.4 | 10.8 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 50 | Spawn share.  |
| polar-loop | FFA | 4 | Easy | 0 | Standard | 0: 66.7, 1: 33.3, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 168.4 / 173.7 | 11.0 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 120 | Spawn share.  |
| polar-loop | FFA | 4 | Easy | 1 | Quick | 0: 33.3, 1: 0.0, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 79.9 / 86.0 | 9.9 |  | 0.0 |  | 3/0.0, 4/25.0, 2/50.0, 2/0.0 | 57 | Spawn share.  |
| polar-loop | FFA | 4 | Easy | 1 | Standard | 0: 0.0, 1: 0.0, 2: 66.7, 3: 33.3 | 0.0 | 0.0 | 193.0 / 213.6 | 9.9 |  | 0.0 |  | 4/0.0, 11/28.6, 10/14.3, 6/50.0 | 130 | Spawn share.  |
| polar-loop | FFA | 4 | Normal | 0 | Quick | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 69.6 / 88.7 | 7.4 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 60 | Spawn share.  |
| polar-loop | FFA | 4 | Normal | 0 | Standard | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 177.1 / 231.2 | 8.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 141 | Spawn share.  |
| polar-loop | FFA | 4 | Normal | 1 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 96.5 / 100.2 | 8.2 |  | 0.0 |  | 6/50.0, 3/0.0, 2/0.0, 4/33.3 | 87 | Spawn share.  |
| polar-loop | FFA | 4 | Normal | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 208.7 / 209.3 | 8.3 |  | 0.0 |  | 7/40.0, 10/0.0, 7/40.0, 12/14.3 | 195 | Spawn share.  |
| polar-loop | FFA | 4 | Hard | 0 | Quick | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 90.6 / 146.4 | 6.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 79 | Spawn share.  |
| polar-loop | FFA | 4 | Hard | 0 | Standard | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 247.9 / 280.0 | 7.1 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 197 |  |
| polar-loop | FFA | 4 | Hard | 1 | Quick | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 91.8 / 147.0 | 7.3 |  | 0.0 |  | 5/0.0, 6/33.3, 3/33.3, 2/0.0 | 83 |  |
| polar-loop | FFA | 4 | Hard | 1 | Standard | 0: 33.3, 1: 0.0, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 240.6 / 248.5 | 8.0 |  | 0.0 |  | 7/20.0, 11/12.5, 9/28.6, 6/33.3 | 202 | Spawn share.  |
| polar-loop | FFA | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 57.3 / 90.0 | 8.3 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 46 | Spawn share.  |
| polar-loop | FFA | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 33.3, 2: 0.0, 3: 66.7 | 0.0 | 0.0 | 144.9 / 164.9 | 8.7 |  | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 121 | Spawn share.  |
| polar-loop | FFA | 4 | Mixed | 1 | Quick | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 51.1 / 65.6 | 10.3 |  | 0.0 |  | 4/50.0, 0/-, 3/0.0, 2/0.0 | 41 |  |
| polar-loop | FFA | 4 | Mixed | 1 | Standard | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 143.1 / 177.2 | 9.5 |  | 0.0 |  | 4/25.0, 6/16.7, 6/20.0, 3/0.0 | 104 |  |
| polar-loop | KotH | 2 | Easy | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 14.7 / 35.7 | 6.5 | 55.5, 44.5 | 4.4 |  | 0/-, 0/-, 0/-, 0/- | 4 | Spawn share.  |
| polar-loop | KotH | 2 | Easy | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 47.2 / 54.8 | 6.0 | 58.6, 41.4 | 3.2 |  | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| polar-loop | KotH | 2 | Easy | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 14.7 / 48.6 | 5.4 | 42.5, 57.5 | 18.0 |  | 0/-, 1/100.0, 0/-, 0/- | 5 | Spawn share.  |
| polar-loop | KotH | 2 | Easy | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 40.7 / 58.6 | 5.2 | 43.0, 57.0 | 11.0 |  | 2/50.0, 3/50.0, 1/100.0, 0/- | 10 | Spawn share.  |
| polar-loop | KotH | 2 | Normal | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 23.2 / 28.2 | 2.6 | 47.1, 52.9 | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| polar-loop | KotH | 2 | Normal | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 51.1 / 68.8 | 3.0 | 38.4, 61.6 | 1.0 |  | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| polar-loop | KotH | 2 | Normal | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 23.2 / 36.3 | 1.5 | 51.2, 48.8 | 0.0 |  | 0/-, 0/-, 1/100.0, 0/- | 12 | Spawn share.  |
| polar-loop | KotH | 2 | Normal | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 53.1 / 70.8 | 3.2 | 39.6, 60.4 | 1.0 |  | 2/0.0, 1/0.0, 2/100.0, 0/- | 21 | Spawn share.  |
| polar-loop | KotH | 2 | Hard | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 21.7 / 29.0 | 3.5 | 60.9, 39.1 | 0.0 |  | 0/-, 0/-, 0/-, 0/- | 8 | Spawn share.  |
| polar-loop | KotH | 2 | Hard | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 53.2 / 85.7 | 3.5 | 57.0, 43.0 | 0.5 |  | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share.  |
| polar-loop | KotH | 2 | Hard | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 29.0 / 38.1 | 2.8 | 64.0, 36.0 | 9.2 |  | 0/-, 1/0.0, 0/-, 0/- | 12 | Spawn share.  |
| polar-loop | KotH | 2 | Hard | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 59.3 / 88.4 | 4.0 | 66.1, 33.9 | 4.7 |  | 2/50.0, 4/50.0, 0/-, 0/- | 25 | Spawn share.  |
| polar-loop | KotH | 2 | Mixed | 0 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 20.0 / 26.7 | 5.5 | 32.2, 67.8 | 1.0 |  | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| polar-loop | KotH | 2 | Mixed | 0 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 30.3 / 48.8 | 5.0 | 32.6, 67.4 | 1.0 |  | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| polar-loop | KotH | 2 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 20.0 / 26.7 | 5.5 | 32.2, 67.8 | 1.0 |  | 1/0.0, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| polar-loop | KotH | 2 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7 | 0.0 | 0.0 | 31.9 / 54.6 | 5.2 | 29.2, 70.8 | 0.6 |  | 1/0.0, 1/0.0, 1/0.0, 0/- | 6 | Spawn share.  |
| polar-loop | KotH | 3 | Easy | 0 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 39.6 / 55.3 | 10.4 | 29.4, 33.6, 37.0 | 31.3 |  | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| polar-loop | KotH | 3 | Easy | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 64.3 / 89.5 | 11.0 | 29.5, 38.2, 32.3 | 22.0 |  | 0/-, 0/-, 0/-, 0/- | 26 | Spawn share.  |
| polar-loop | KotH | 3 | Easy | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 39.6 / 57.6 | 10.9 | 37.1, 33.7, 29.2 | 22.5 |  | 4/33.3, 2/0.0, 3/33.3, 0/- | 14 |  |
| polar-loop | KotH | 3 | Easy | 1 | Standard | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 95.7 / 102.7 | 11.3 | 40.5, 28.1, 31.4 | 16.5 |  | 5/25.0, 5/25.0, 5/40.0, 2/0.0 | 32 | Spawn share.  |
| polar-loop | KotH | 3 | Normal | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 35.4 / 80.4 | 6.7 | 27.9, 44.5, 27.6 | 8.1 |  | 0/-, 0/-, 0/-, 0/- | 23 | Spawn share.  |
| polar-loop | KotH | 3 | Normal | 0 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 87.7 / 118.7 | 7.5 | 35.9, 39.9, 24.2 | 5.0 |  | 0/-, 0/-, 0/-, 0/- | 48 | Spawn share.  |
| polar-loop | KotH | 3 | Normal | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 35.4 / 55.4 | 6.5 | 20.5, 47.4, 32.0 | 3.5 |  | 1/0.0, 1/0.0, 1/0.0, 0/- | 22 | Spawn share.  |
| polar-loop | KotH | 3 | Normal | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 101.0 / 102.6 | 7.8 | 28.9, 43.7, 27.3 | 3.1 |  | 2/50.0, 4/33.3, 2/50.0, 0/- | 43 | Spawn share.  |
| polar-loop | KotH | 3 | Hard | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 20.0 / 53.0 | 5.3 | 8.5, 64.1, 27.5 | 3.4 |  | 0/-, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| polar-loop | KotH | 3 | Hard | 0 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 85.4 / 103.2 | 7.0 | 31.4, 45.0, 23.6 | 8.6 |  | 0/-, 0/-, 0/-, 0/- | 47 | Spawn share.  |
| polar-loop | KotH | 3 | Hard | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 20.0 / 28.4 | 2.8 | 27.7, 66.8, 5.5 | 3.5 |  | 1/0.0, 1/0.0, 0/-, 0/- | 15 | Spawn share.  |
| polar-loop | KotH | 3 | Hard | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 61.5 / 81.1 | 5.7 | 28.3, 64.6, 7.1 | 9.6 |  | 1/0.0, 4/33.3, 2/0.0, 0/- | 31 | Spawn share.  |
| polar-loop | KotH | 3 | Mixed | 0 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 33.6 / 34.3 | 9.4 | 45.7, 47.4, 6.9 | 0.6 |  | 0/-, 0/-, 0/-, 0/- | 11 | Spawn share.  |
| polar-loop | KotH | 3 | Mixed | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3 | 0.0 | 0.0 | 55.5 / 85.0 | 9.3 | 37.2, 42.0, 20.7 | 3.0 |  | 0/-, 0/-, 0/-, 0/- | 23 |  |
| polar-loop | KotH | 3 | Mixed | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 33.6 / 34.3 | 9.4 | 45.7, 47.4, 6.9 | 0.6 |  | 0/-, 1/0.0, 0/-, 0/- | 11 | Spawn share.  |
| polar-loop | KotH | 3 | Mixed | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 50.0 / 52.4 | 9.2 | 40.5, 55.0, 4.5 | 2.9 |  | 1/0.0, 1/0.0, 2/0.0, 0/- | 17 | Spawn share.  |
| polar-loop | KotH | 4 | Easy | 0 | Quick | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 35.1 / 52.6 | 14.4 | 26.9, 19.8, 30.5, 22.9 | 17.7 |  | 0/-, 0/-, 0/-, 0/- | 22 |  |
| polar-loop | KotH | 4 | Easy | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 85.6 / 112.3 | 16.1 | 30.8, 22.7, 28.0, 18.5 | 18.8 |  | 0/-, 0/-, 0/-, 0/- | 51 |  |
| polar-loop | KotH | 4 | Easy | 1 | Quick | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 34.9 / 38.7 | 17.4 | 25.0, 26.4, 23.9, 24.7 | 10.7 |  | 2/0.0, 2/50.0, 3/0.0, 0/- | 17 |  |
| polar-loop | KotH | 4 | Easy | 1 | Standard | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 77.6 / 87.5 | 16.9 | 24.5, 25.0, 25.7, 24.8 | 14.0 |  | 4/0.0, 7/40.0, 6/20.0, 2/50.0 | 37 |  |
| polar-loop | KotH | 4 | Normal | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 43.6 / 51.4 | 12.3 | 9.5, 39.8, 24.5, 26.2 | 4.3 |  | 0/-, 0/-, 0/-, 0/- | 32 | Spawn share.  |
| polar-loop | KotH | 4 | Normal | 0 | Standard | 0: 0.0, 1: 0.0, 2: 66.7, 3: 33.3 | 0.0 | 0.0 | 134.4 / 145.2 | 11.3 | 12.7, 25.2, 35.9, 26.3 | 5.3 |  | 0/-, 0/-, 0/-, 0/- | 96 | Spawn share.  |
| polar-loop | KotH | 4 | Normal | 1 | Quick | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 55.7 / 62.2 | 12.6 | 16.9, 33.5, 11.8, 37.8 | 4.7 |  | 3/33.3, 2/50.0, 1/0.0, 1/0.0 | 37 | Spawn share.  |
| polar-loop | KotH | 4 | Normal | 1 | Standard | 0: 0.0, 1: 66.7, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 111.9 / 134.1 | 12.4 | 24.0, 30.0, 21.5, 24.5 | 4.2 |  | 4/25.0, 3/50.0, 3/0.0, 2/0.0 | 75 | Spawn share.  |
| polar-loop | KotH | 4 | Hard | 0 | Quick | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 63.2 / 70.9 | 11.7 | 18.2, 25.8, 33.2, 22.8 | 9.2 |  | 0/-, 0/-, 0/-, 0/- | 44 | Spawn share.  |
| polar-loop | KotH | 4 | Hard | 0 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 128.3 / 138.5 | 10.7 | 21.4, 30.6, 24.3, 23.8 | 4.4 |  | 0/-, 0/-, 0/-, 0/- | 101 |  |
| polar-loop | KotH | 4 | Hard | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 51.5 / 51.7 | 12.1 | 25.2, 23.4, 29.0, 22.4 | 5.9 |  | 2/0.0, 2/0.0, 1/0.0, 0/- | 36 |  |
| polar-loop | KotH | 4 | Hard | 1 | Standard | 0: 33.3, 1: 33.3, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 143.8 / 162.8 | 11.4 | 27.9, 28.1, 20.8, 23.2 | 5.2 |  | 5/0.0, 8/40.0, 7/40.0, 7/40.0 | 125 |  |
| polar-loop | KotH | 4 | Mixed | 0 | Quick | 0: 33.3, 1: 0.0, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 50.3 / 52.5 | 14.0 | 24.7, 16.9, 30.7, 27.7 | 9.9 |  | 0/-, 0/-, 0/-, 0/- | 34 |  |
| polar-loop | KotH | 4 | Mixed | 0 | Standard | 0: 66.7, 1: 0.0, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 83.1 / 132.9 | 13.6 | 32.3, 18.8, 31.3, 17.6 | 7.0 |  | 0/-, 0/-, 0/-, 0/- | 77 | Spawn share.  |
| polar-loop | KotH | 4 | Mixed | 1 | Quick | 0: 0.0, 1: 0.0, 2: 66.7, 3: 33.3 | 0.0 | 0.0 | 50.8 / 51.8 | 13.1 | 27.5, 4.8, 38.7, 29.0 | 13.7 |  | 2/50.0, 2/50.0, 1/0.0, 0/- | 38 | Spawn share.  |
| polar-loop | KotH | 4 | Mixed | 1 | Standard | 0: 66.7, 1: 0.0, 2: 0.0, 3: 33.3 | 0.0 | 0.0 | 101.8 / 137.1 | 13.2 | 29.3, 21.9, 23.0, 25.8 | 13.2 |  | 3/33.3, 8/16.7, 5/40.0, 1/100.0 | 89 | Spawn share.  |
| polar-loop | LSS | 2 | Easy | 0 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 19.8 / 19.8 | 3.0 |  | 0.0 | 19.8 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| polar-loop | LSS | 2 | Easy | 0 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 19.8 / 19.8 | 3.0 |  | 0.0 | 19.8 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| polar-loop | LSS | 2 | Easy | 1 | Quick | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 19.8 / 20.6 | 3.0 |  | 0.0 | 19.8 | 1/0.0, 0/-, 1/0.0, 0/- | 3 | Spawn share.  |
| polar-loop | LSS | 2 | Easy | 1 | Standard | 0: 0.0, 1: 100.0 | 0.0 | 0.0 | 19.8 / 20.6 | 3.0 |  | 0.0 | 19.8 | 1/0.0, 0/-, 1/0.0, 0/- | 3 | Spawn share.  |
| polar-loop | LSS | 2 | Normal | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 45.8 / 49.4 | 1.5 |  | 0.0 | 45.8 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| polar-loop | LSS | 2 | Normal | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 45.8 / 49.4 | 1.5 |  | 0.0 | 45.8 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| polar-loop | LSS | 2 | Normal | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 43.5 / 45.8 | 1.6 |  | 0.0 | 43.5 | 1/0.0, 1/100.0, 1/0.0, 0/- | 7 | Spawn share.  |
| polar-loop | LSS | 2 | Normal | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 43.5 / 45.8 | 1.6 |  | 0.0 | 43.5 | 1/0.0, 1/100.0, 1/0.0, 0/- | 7 | Spawn share.  |
| polar-loop | LSS | 2 | Hard | 0 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 66.3 / 76.3 | 1.0 |  | 0.0 | 66.3 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| polar-loop | LSS | 2 | Hard | 0 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 66.3 / 76.3 | 1.0 |  | 0.0 | 66.3 | 0/-, 0/-, 0/-, 0/- | 3 | Spawn share.  |
| polar-loop | LSS | 2 | Hard | 1 | Quick | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 66.3 / 76.3 | 1.0 |  | 0.0 | 66.3 | 1/100.0, 0/-, 1/100.0, 0/- | 3 | Spawn share.  |
| polar-loop | LSS | 2 | Hard | 1 | Standard | 0: 100.0, 1: 0.0 | 0.0 | 0.0 | 66.3 / 76.3 | 1.0 |  | 0.0 | 66.3 | 1/100.0, 0/-, 1/100.0, 0/- | 3 | Spawn share.  |
| polar-loop | LSS | 2 | Mixed | 0 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 12.9 / 24.6 | 3.6 |  | 0.0 | 12.9 | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| polar-loop | LSS | 2 | Mixed | 0 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 12.9 / 24.6 | 3.6 |  | 0.0 | 12.9 | 0/-, 0/-, 0/-, 0/- | 6 | Spawn share.  |
| polar-loop | LSS | 2 | Mixed | 1 | Quick | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 12.9 / 41.0 | 2.7 |  | 0.0 | 12.9 | 0/-, 0/-, 1/100.0, 0/- | 6 | Spawn share.  |
| polar-loop | LSS | 2 | Mixed | 1 | Standard | 0: 66.7, 1: 33.3 | 0.0 | 0.0 | 12.9 / 41.0 | 2.7 |  | 0.0 | 12.9 | 0/-, 0/-, 1/100.0, 0/- | 6 | Spawn share.  |
| polar-loop | LSS | 3 | Easy | 0 | Quick | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 30.5 / 32.7 | 3.8 |  | 0.0 | 30.5 | 0/-, 0/-, 0/-, 0/- | 13 | Spawn share.  |
| polar-loop | LSS | 3 | Easy | 0 | Standard | 0: 100.0, 1: 0.0, 2: 0.0 | 0.0 | 0.0 | 30.5 / 32.7 | 3.8 |  | 0.0 | 30.5 | 0/-, 0/-, 0/-, 0/- | 13 | Spawn share.  |
| polar-loop | LSS | 3 | Easy | 1 | Quick | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 32.7 / 50.2 | 3.2 |  | 0.0 | 32.7 | 1/100.0, 0/-, 1/0.0, 0/- | 11 | Spawn share.  |
| polar-loop | LSS | 3 | Easy | 1 | Standard | 0: 66.7, 1: 33.3, 2: 0.0 | 0.0 | 0.0 | 32.7 / 50.2 | 3.2 |  | 0.0 | 32.7 | 1/100.0, 0/-, 1/0.0, 0/- | 11 | Spawn share.  |
| polar-loop | LSS | 3 | Normal | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 23.7 / 45.0 | 4.0 |  | 0.0 | 23.7 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| polar-loop | LSS | 3 | Normal | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 23.7 / 45.0 | 4.0 |  | 0.0 | 23.7 | 0/-, 0/-, 0/-, 0/- | 9 | Spawn share.  |
| polar-loop | LSS | 3 | Normal | 1 | Quick | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 45.0 / 70.9 | 2.6 |  | 0.0 | 45.0 | 1/100.0, 1/0.0, 1/100.0, 0/- | 15 | Spawn share.  |
| polar-loop | LSS | 3 | Normal | 1 | Standard | 0: 33.3, 1: 66.7, 2: 0.0 | 0.0 | 0.0 | 45.0 / 70.9 | 2.6 |  | 0.0 | 45.0 | 1/100.0, 1/0.0, 1/100.0, 0/- | 15 | Spawn share.  |
| polar-loop | LSS | 3 | Hard | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 12.8 / 12.8 | 9.4 |  | 0.0 | 12.8 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| polar-loop | LSS | 3 | Hard | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0 | 0.0 | 0.0 | 12.8 / 12.8 | 9.4 |  | 0.0 | 12.8 | 0/-, 0/-, 0/-, 0/- | 12 | Spawn share.  |
| polar-loop | LSS | 3 | Hard | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 12.8 / 24.2 | 7.2 |  | 0.0 | 12.8 | 1/0.0, 0/-, 1/0.0, 0/- | 14 | Spawn share.  |
| polar-loop | LSS | 3 | Hard | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3 | 0.0 | 0.0 | 12.8 / 24.2 | 7.2 |  | 0.0 | 12.8 | 1/0.0, 0/-, 1/0.0, 0/- | 14 | Spawn share.  |
| polar-loop | LSS | 3 | Mixed | 0 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 23.3 / 28.8 | 6.0 |  | 0.0 | 23.3 | 0/-, 0/-, 0/-, 0/- | 11 | Spawn share.  |
| polar-loop | LSS | 3 | Mixed | 0 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 23.3 / 28.8 | 6.0 |  | 0.0 | 23.3 | 0/-, 0/-, 0/-, 0/- | 11 | Spawn share.  |
| polar-loop | LSS | 3 | Mixed | 1 | Quick | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 10.7 / 42.1 | 5.9 |  | 0.0 | 10.7 | 2/50.0, 0/-, 1/0.0, 0/- | 14 | Spawn share.  |
| polar-loop | LSS | 3 | Mixed | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7 | 0.0 | 0.0 | 10.7 / 42.1 | 5.9 |  | 0.0 | 10.7 | 2/50.0, 0/-, 1/0.0, 0/- | 14 | Spawn share.  |
| polar-loop | LSS | 4 | Easy | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 25.2 / 25.2 | 7.1 |  | 0.0 | 25.2 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| polar-loop | LSS | 4 | Easy | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 25.2 / 25.2 | 7.1 |  | 0.0 | 25.2 | 0/-, 0/-, 0/-, 0/- | 18 | Spawn share.  |
| polar-loop | LSS | 4 | Easy | 1 | Quick | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 28.0 / 51.3 | 5.2 |  | 0.0 | 28.0 | 1/100.0, 0/-, 0/-, 2/0.0 | 15 | Spawn share.  |
| polar-loop | LSS | 4 | Easy | 1 | Standard | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 28.0 / 51.3 | 5.2 |  | 0.0 | 28.0 | 1/100.0, 0/-, 0/-, 2/0.0 | 15 | Spawn share.  |
| polar-loop | LSS | 4 | Normal | 0 | Quick | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 21.1 / 27.2 | 7.8 |  | 0.0 | 21.1 | 0/-, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| polar-loop | LSS | 4 | Normal | 0 | Standard | 0: 0.0, 1: 100.0, 2: 0.0, 3: 0.0 | 0.0 | 0.0 | 21.1 / 27.2 | 7.8 |  | 0.0 | 21.1 | 0/-, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| polar-loop | LSS | 4 | Normal | 1 | Quick | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 21.1 / 25.0 | 8.0 |  | 0.0 | 21.1 | 1/100.0, 0/-, 0/-, 0/- | 19 | Spawn share.  |
| polar-loop | LSS | 4 | Normal | 1 | Standard | 0: 0.0, 1: 66.7, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 21.1 / 25.0 | 8.0 |  | 0.0 | 21.1 | 1/100.0, 0/-, 0/-, 0/- | 19 | Spawn share.  |
| polar-loop | LSS | 4 | Hard | 0 | Quick | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 35.5 / 37.9 | 5.1 |  | 0.0 | 35.5 | 0/-, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| polar-loop | LSS | 4 | Hard | 0 | Standard | 0: 0.0, 1: 0.0, 2: 100.0, 3: 0.0 | 0.0 | 0.0 | 35.5 / 37.9 | 5.1 |  | 0.0 | 35.5 | 0/-, 0/-, 0/-, 0/- | 20 | Spawn share.  |
| polar-loop | LSS | 4 | Hard | 1 | Quick | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 39.9 / 56.6 | 4.2 |  | 0.0 | 39.9 | 2/50.0, 1/100.0, 1/100.0, 0/- | 21 | Spawn share.  |
| polar-loop | LSS | 4 | Hard | 1 | Standard | 0: 0.0, 1: 33.3, 2: 66.7, 3: 0.0 | 0.0 | 0.0 | 39.9 / 56.6 | 4.2 |  | 0.0 | 39.9 | 2/50.0, 1/100.0, 1/100.0, 0/- | 21 | Spawn share.  |
| polar-loop | LSS | 4 | Mixed | 0 | Quick | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 30.6 / 60.4 | 5.1 |  | 0.0 | 30.6 | 0/-, 0/-, 0/-, 0/- | 17 |  |
| polar-loop | LSS | 4 | Mixed | 0 | Standard | 0: 0.0, 1: 33.3, 2: 33.3, 3: 33.3 | 0.0 | 0.0 | 30.6 / 60.4 | 5.1 |  | 0.0 | 30.6 | 0/-, 0/-, 0/-, 0/- | 17 |  |
| polar-loop | LSS | 4 | Mixed | 1 | Quick | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 34.0 / 53.1 | 5.3 |  | 0.0 | 34.0 | 2/100.0, 0/-, 2/50.0, 0/- | 23 |  |
| polar-loop | LSS | 4 | Mixed | 1 | Standard | 0: 33.3, 1: 33.3, 2: 33.3, 3: 0.0 | 0.0 | 0.0 | 34.0 / 53.1 | 5.3 |  | 0.0 | 34.0 | 2/100.0, 0/-, 2/50.0, 0/- | 23 |  |
