# Sprite review

Before is 42af596. After shows the character and object branch in isolation.
The paired match frames show tick 273 with the first gift, fixed Blizzard
and King of the Hill. A timeout draw supplies the results screen.

- `after-poses1.png` through `after-poses4.png` show actual cached slot textures.
  Each group of three columns is Classic, Stripe, Contrast. Each column has
  the four facings and 47 rows from the [atlas guide](../../../assets/sprites/README.md).
- `after-slides1.png` through `after-slides4.png` show six palettes left to
  right (Blue, Orange, Green, Pink, Red, Purple) and the same three caps top
  to bottom. Each block contains six poses in all eight directions.
- `after-objects.png` samples the native drawing functions at representative
  stages, including rain, damage, snow load and both snowman states.

A temporary C++ capture harness called the client renderer under Xvfb.
A separate spawn check cycled each slot through all six colours on all five
native maps at both UI sizes, Clear and Blizzard, two and four players
(240 renders). Human motion and colour readability testing remains pending.

Release timings cover the 640×360 scene and nearest 1280×720 presentation into
render textures with GPU synchronization, four stationary players, Polar Loop,
Blizzard, King of the Hill and presents enabled. The harness advanced one tick
every two frames, discarded 20 warmup frames and measured 200 frames with
`LP_NUM_THREADS=4`. Simulation, image saving and window swap were outside the
timer. Shared host load varies.

| Revision | Mean ms | Worst ms |
| --- | ---: | ---: |
| Before | 43.67 | 81.75 |
| After | 9.76 | 36.47 |

The mean fits 60 Hz. Some frames exceed 16.67 ms. Test the merged renderer
with live combat and the target display before relying on sustained 60 fps.
