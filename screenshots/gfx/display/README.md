# Display pass comparison

The Xvfb pairs show the original renderer (42af596) and the default Arcade
style at 1280×720. The suffix 2 means two bots with Standard UI. The suffix
4 means four bots with Large UI. Both maps show King of the Hill at tick
248 with fixed Blizzard weather and a present. Results are from the
four-player Snowfort Courtyard game. The title uses the same 80 updates
of 1/30 second in each capture. Inspect at full size to see the aperture
mask and scanlines.

A temporary Release harness used Exhibition, SceneRenderer and the client
presentation path with a 1280×720 render texture. For Snowfort Courtyard
with four bots, it measured 280 frames after 20 warm-up frames, stepping
once every two frames and synchronizing GPU completion each frame. Times
include drawing and presentation to the texture. Window swap, audio,
input handling and PNG encoding are excluded.

Two paired runs on the shared machine gave these average / worst milliseconds.

| Renderer | Run | Before | Arcade | CRT |
| --- | --- | --- | --- | --- |
| RTX 5090 | 1 | 4.56 / 7.77 | 3.68 / 5.81 | 3.88 / 7.65 |
| RTX 5090 | 2 | 5.89 / 10.82 | 4.85 / 9.00 | 4.25 / 11.44 |
| Xvfb llvmpipe | 1 | 15.24 / 46.23 | 14.61 / 28.50 | — |
| Xvfb llvmpipe | 2 | 33.27 / 105.97 | 17.13 / 47.93 | — |

The GPU stayed within 16.67 ms in these runs. Shared system load varied
considerably, so these numbers do not establish a speedup. Software rendering
missed the frame budget. Human readability playtests are pending.
