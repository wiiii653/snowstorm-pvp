# Snowfield

`snowfield.png` is the original output of the built-in OpenAI image generation
 tool, created on 2026-10-20 for this project. No reference image was supplied.
The renderer uses nearest-neighbor sampling and a translucent pale snow overlay
to keep the surface below the contrast of players and cover. It is a required
client asset, staged by the existing CMake asset target. No new dependencies.

## Generation prompt

Use case: stylized-concept. Asset type: production game terrain texture for Snowstorm PvP, a cozy retro pixel art snowball battle. Generate one flat rectangular overhead snow ground texture, landscape aspect 2:1, no perspective, no border. Pale blue white packed snow with sparse delicate wind-carved drifts, subtle ice flecks and softly shaded snow grains. Restrained icy blue shadows, ivory highlights, very low contrast so small blue and orange player sprites remain legible. Consistent small crisp square pixel clusters, 16-bit console aesthetic. Entire image is walkable empty snow ground. No objects, trees, rocks, people, footprints, text, UI, shadows from objects or watermark. This texture will be mapped once across the whole rectangular game arena; keep all edges equally pale and unobtrusive.
