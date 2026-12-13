# Computer difficulty

F2 selects CPU Easy, Normal or Hard independently for each active slot. Each
computer owns its own fixed-tick input adapter. The title shows P2's level in
two-player mode. Legacy `ai_difficulty` still loads (Normal when absent).
Applying setup starts a new match and rematches retain the selected levels.

| Behavior | Easy | Normal | Hard |
| --- | --- | --- | --- |
| Decision interval | 12 ticks / 0.4 seconds | 6 ticks / 0.2 seconds | 3 ticks / 0.1 seconds |
| Aim | Tick-derived error up to about 8 degrees, limited lead | Original leading aim | Predictive interception with longer lead |
| Projectile awareness | 0.35 seconds ahead | 0.65 seconds ahead | 0.85 seconds ahead |
| Defensive slides | Disabled | Enabled | Enabled with earlier threat reaction |
| Strafing | Three-second direction changes | Original two-second changes | Tick-derived direction variation |

All levels navigate cover, use defensive building, and submit ordinary World
commands. Damage, health, movement limits, cooldowns, walls, hazards and slide
balance are shared with humans. Faster decisions can use firing cooldowns more
closely; they never shorten them. Easy trades aim/reaction quality for a gentler
practice opponent. No setting reads unissued player input.

With three or four players the adapter prioritizes nearby visible living opponents
and gives extra weight to players in the hill. Computers approach separate points
inside the ring, make room for nearby players and divert for reachable nearby
presents when unpowered. Headless tests cover four computers in Free for All, King of
the Hill and Last Snowman Standing on all eight native maps at every difficulty.

Navigation uses the existing bounded grid. Firing candidates and sight checks
include extra clearance so movement followed by launch validation does not trap
the bot oscillating at a tree edge. Actual collision rules remain unchanged.
Direction/aim variation derives from ticks and slot IDs, without wall clocks or
shared random state. Same-build replay is tested; cross-platform bitwise identity
is not claimed.

All levels share weather rules. Aim and incoming-projectile estimates account for
current blizzard wind; Easy applies its usual reduced prediction fraction.
The estimate cannot anticipate a later gust perfectly, so shots can still miss.
Weather does not grant extra movement, damage or firing privileges.

Automated checks cover all three levels on all bundled JSON/LDtk maps, fixed
combat limits, invalid settings and reset/replay behavior. Human comparisons are
still needed to establish how difficult or enjoyable each level feels.

## Capture the Flag

Computers pursue a missing home flag first. Otherwise they run the enemy
flag home, escort their teammate or go for the steal. They give opposing
carriers priority and ignore allies when aiming and dodging. They can collect
gifts along a route. All three difficulties exercise captures against an idle
opponent on each bundled map in the headless tests.

## King of the Hill

At every difficulty, the computer prioritizes getting into the active ring and
holds position inside it. The same swept grid planner finds paths around cover
toward the objective. Targeting, threat reactions and defensive building still
use each difficulty's ordinary command logic. An unpowered computer may divert
to a visible gift within three units when the opponent is farther than five units
or knocked out. Incoming-shot reactions can interrupt the route. Default Free
for All retains its existing combat and navigation priorities.
