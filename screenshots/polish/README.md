# Arcade polish checks

Xvfb with software rendering, default Arcade display style, 1280×720.
Each pair shows Standard and Large UI.

- [Accessibility Standard](accessibility-standard.png) and [Large](accessibility-large.png) show F4 after pressing Up from Music.
- [CTF Standard](capture-the-flag-4-standard.png) and [Large](capture-the-flag-4-large.png) show NOEL and three bots.
- Free for All uses [two slots Standard](free-for-all-2-standard.png), [two Large](free-for-all-2-large.png), [three Standard](free-for-all-3-standard.png) and [three Large](free-for-all-3-large.png). These HUD captures use the client's screenshot option.
- The [Standard highlight](auto-replay-standard.png) and [Large highlight](auto-replay-large.png) follow a five-point King of the Hill finish on a temporary Frosty Crossroads variant with one hill at P1's spawn. [Escape on Standard](results-standard.png) and [natural completion on Large](results-large.png) both return to Rematch.
- [SDL virtual rumble log](rumble.log) comes from `snowstorm_controller_tests '[rumble]'`. P2 moves from a virtual DualSense to a virtual Xbox after swapping slots. Each line shows low motor, high motor and callback count. Physical strength, comfort and multiplayer readability still need human checks.
