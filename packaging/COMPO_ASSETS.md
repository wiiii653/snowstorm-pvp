# Snowstorm PvP competition assets

The two original tracker-style compositions, Polar Lights (winter-bell.wav)
and Cold Snap (arcade.wav), and the native snowfield are synthesized by
tools/compo_assets.py using only the Python standard library. The music
uses oscillators and seeded noise without external samples.

The synthesized effects and weather loops come from tools/generate_arcade_audio.py. Character
art comes from tools/generate_pixel_assets.py and tools/player_sprite_art.py.
The game draws its own bitmap lettering, winter scenery and HUD. The
regular edition's supplied MP3 recordings and generated terrain image
are excluded from this package. Third-party notices are in ../licenses.

The monitor shader in shaders/monitor.frag is original project GLSL source
distributed on the same terms as the client code.
