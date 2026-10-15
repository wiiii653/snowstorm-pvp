#!/usr/bin/env python3
"""Original short arcade cues. Deterministic, stdlib-only 22.05 kHz mono PCM."""
import math
import random
import struct
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / 'assets' / 'audio'
ROOT.mkdir(parents=True, exist_ok=True)
# Duration, starting pitch, ending pitch, noise mix, arpeggio semitones.
CUES = {
    'throw': (.12, 850, 180, .45, (0,)),
    'slide': (.84, 180, 55, .35, (0,)),
    'hit': (.18, 150, 45, .65, (0,)),
    'knockout': (.55, 330, 65, .3, (0, -3, -7, -12)),
    'build': (.20, 120, 340, .45, (0,)),
    'shatter': (.38, 1500, 550, .6, (0, 7, 12, 19)),
    'respawn': (.40, 440, 440, .03, (0, 4, 7, 12)),
    'finish': (.85, 392, 392, .02, (0, 4, 7, 12, 7, 12)),
}
for name, (duration, start, end, noise, notes) in CUES.items():
    rng = random.Random(42)
    samples = []
    phase = 0.0
    count = int(duration * 22050)
    for i in range(count):
        t = i / count
        note = notes[min(int(t * len(notes)), len(notes) - 1)]
        frequency = (start + (end - start) * t) * 2 ** (note / 12)
        phase += frequency / 22050
        # Triangle oscillator avoids harsh square-wave aliasing; soft attack/release.
        tone = 1 - 4 * abs((phase % 1) - .5)
        envelope = min(i / 160, 1) * (1 - t) ** 1.4
        signal = (tone * (1 - noise) + rng.uniform(-1, 1) * noise) * envelope
        samples.append(int(signal * 15000))
    with wave.open(str(ROOT / (name + '.wav')), 'wb') as output:
        output.setparams((1, 2, 22050, 0, 'NONE', 'not compressed'))
        output.writeframes(struct.pack('<' + 'h' * len(samples), *samples))
