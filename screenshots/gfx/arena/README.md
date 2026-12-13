# Arena comparison

The before directory uses main at 42af596. The after directory uses the arena
branch in isolation. Both sets were rendered in Xvfb at 640×360 and presented
at 1280×720. The title is three seconds into the animation.

The match captures use Exhibition bots at tick 250 in King of the Hill with
presents enabled. Two players use Clear, four players use Blizzard. Snowfort
Courtyard uses Standard UI and Polar Loop uses Large. Both use a fixed target
of 30 to keep the scenes comparable. The results capture finishes Polar Loop
with four players.

Frame timings include the four-player Polar Loop simulation every second frame,
feedback, native rendering, nearest-neighbour presentation into a 1280×720
render texture and a GL completion fence. The Release harness warms up for 30
frames at tick 250 and measures the next 300 frames without PNG readbacks.
This measures software rendering under shared machine load. Physical display,
controller and human readability testing remain open.

| Xvfb, LP_NUM_THREADS=4 | Average | Worst |
| --- | ---: | ---: |
| 42af596 | 20.15 ms | 44.65 ms |
| Arena branch | 9.28 ms | 23.98 ms |

These were consecutive runs. Load varied across runs. Another final build run
averaged 14.18 ms with a 46.05 ms peak. Sustained 60 FPS remains unverified.
