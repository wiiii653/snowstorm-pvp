# Snowfield

Run `python3 tools/generate_snowfield.py` from the repository root to reproduce
`snowfield.png`. The generator uses Python's standard library and a fixed seed.
It lays out ten by seven 64×40 tiles on a 640×280 canvas. Broad ridges cross
tile boundaries and each tile contributes wind lips, ice flecks and crystals.

Lighting.cpp adds paths from the loaded spawns toward the centre and cover,
a snowy fence, pools of light, map colours and shadows at native resolution.
Ice sheen and tracks are drawn separately. The competition staging script
continues to provide its own 640×280 base under these same layers.
