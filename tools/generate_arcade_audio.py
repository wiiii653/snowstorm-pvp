#!/usr/bin/env python3
"""Snowstorm sound bank. Run from anywhere with stock Python 3."""
import math
import random
import struct
import wave
from pathlib import Path

RATE = 22050
ROOT = Path(__file__).resolve().parents[1]
AUDIO = ROOT / 'assets' / 'audio'


class Chip:
    def __init__(self, name):
        self.data = []
        self.name = name
        self.rng = random.Random(name)

    def tone(self, kind, hz, end, duration, level, start=0, duty=.25,
             adsr=(.003, .03, .55, .045), vibrato=0, hold=1, bits=10):
        """Add one swept voice. Times in seconds, vibrato in fractional pitch."""
        attack, decay, sustain, release = adsr
        offset, length = round(start * RATE), round(duration * RATE)
        self.data.extend([0.] * (offset + length - len(self.data)))
        phase = filtered = 0.
        for i in range(length):
            t = i / RATE
            if i % hold == 0:
                freq = hz * (end / hz) ** (t / duration)
                freq *= 1 + vibrato * math.sin(math.tau * 6 * t)
                phase = (phase + hold * freq / RATE) % 1
                if kind == 'noise':
                    # Variable-bandwidth snow, from a low rumble to ice spray.
                    filtered += min(1., freq * hold / RATE) * (self.rng.uniform(-1, 1) - filtered)
                    sample = filtered
                elif kind == 'tri':
                    sample = 4 * abs(phase - .5) - 1
                else:
                    sample = float(phase < duty) - duty
                sample = round(sample * (1 << bits)) / (1 << bits)
            env = min(t / attack, 1 - (1 - sustain) * min(1, max(0, t - attack) / decay))
            env *= min(1, (length - 1 - i) / RATE / release)
            self.data[offset + i] += sample * env * level

    def arp(self, notes, step=.065, base=523.25, level=.36, start=0, bass=False):
        for i, semitones in enumerate(notes):
            hz = base * 2 ** (semitones / 12)
            at = start + i * step
            self.tone('pulse', hz, hz, step * 1.65, level, at,
                      duty=.25 if i % 2 else .375, vibrato=.009)
            if bass and i % 2 == 0:
                self.tone('tri', hz / 4, hz / 4, step * 2, level, at)

    def save(self, echo=0, peak=.53):
        if echo:
            gap = round(echo * RATE)
            dry = self.data[:]
            self.data.extend([0.] * (2 * gap))
            for i, value in enumerate(dry):
                self.data[i + gap] += .22 * value
                self.data[i + gap * 2] += .08 * value
        scale = peak * 32767 / max(map(abs, self.data))
        with wave.open(str(AUDIO / (self.name + '.wav')), 'wb') as out:
            out.setparams((1, 2, RATE, 0, 'NONE', 'PCM'))
            out.writeframes(struct.pack(f'<{len(self.data)}h', *(round(v * scale) for v in self.data)))


def bank():
    for name, low, high in [('throw', 310, 910), ('toss', 390, 1050),
                            ('giant', 96, 330), ('triple', 410, 1200)]:
        c = Chip(name)
        for i in range(3 if name == 'triple' else 1):
            t = .048 * i
            c.tone('noise', 2400, 16000, .114, .56, t, hold=2, bits=6)
            c.tone('tri', low + i * 70, high, .115, .45, t)
            c.tone('pulse', high, low, .055, .23, t, duty=.125)
        if name == 'giant':
            c.tone('tri', 135, 40, .25, .75)
        c.save()

    # Each texture couples a pitched body to a noise transient.
    for name, hz, end, length, colour in [
        ('hit', 290, 55, .16, 16000), ('wall', 540, 130, .09, 9200),
        ('tree', 195, 115, .13, 4200), ('snowman', 740, 330, .18, 6200),
        ('crack', 1040, 275, .115, 18000), ('shatter', 1340, 180, .31, 15200),
        ('slide', 440, 130, .22, 13500), ('stop', 135, 265, .125, 9500),
        ('contested', 128, 99, .21, 1000), ('error', 220, 110, .155, 3600)]:
        c = Chip(name)
        c.tone('tri', hz, end, length, .55)
        c.tone('pulse', hz * 1.5, end, length * .8, .36, duty=.375, hold=2, bits=6)
        c.tone('noise', colour, 900, length, .95, hold=2, bits=6)
        if name == 'shatter':
            c.arp([17, 7, 12, 0], .044, level=.24, start=.055)
        if name == 'tree':
            c.tone('noise', 7000, 850, .235, .7, .042)
        if name == 'snowman':
            c.tone('pulse', 420, 755, .102, .36, .088)
        c.save()

    c = Chip('build')
    c.tone('tri', 110, 523, .27, .45)
    for i in range(3):  # Three courses of packed snow over the eight-tick rise.
        c.tone('noise', 15000, 1100, .085, 1, i / 10, hold=2, bits=5)
        c.tone('pulse', 200 + i * 85, 100 + i * 55, .085, .4, i / 10)
    c.save()

    for name, notes, step, base in [
        ('flag_pickup', [0, 5, 12], .055, 587),
        ('flag_alarm', [6, 0, 6, 0], .095, 294),
        ('flag_drop', [12, 8, 3, -5], .059, 262),
        ('flag_return', [7, 4, 0, 12], .083, 440),
        ('flag_capture', [0, 4, 7, 12, 12, 16, 19, 12], .095, 392),
        ('knockout', [12, 7, 3, 0, -5, -12], .086, 330),
        ('respawn', [0, 7, 12, 16], .073, 523),
        ('gift', [7, 12, 16, 19], .044, 659),
        ('power_giant', [0, 0, 7, 12], .087, 262),
        ('power_triple', [0, 4, 7, 4, 7, 12], .052, 523),
        ('power_shield', [0, 7, 14, 19], .084, 392),
        ('power_build', [0, 5, 9, 12, 17], .067, 330),
        ('expire', [7, 4, 0], .055, 392), ('absorb', [12, 0, 12], .045, 659),
        ('capture', [0], .044, 740), ('warning', [7, 0, 7], .104, 440),
        ('point', [0, 7, 12], .06, 523), ('match', [0, 7, 12, 7, 14, 16], .102, 392),
        ('last', [0], .077, 880), ('count', [0], .126, 440),
        ('go', [0, 4, 7, 12], .064, 659),
        ('finish', [0, 4, 7, 12, 7, 9, 11, 12, 16, 19, 16, 12], .116, 392),
        ('draw', [12, 7, 5, 2, 5, 7, 2, 0], .136, 392),
        ('move', [0], .039, 587), ('confirm', [0, 7], .052, 659),
        ('trophy', [12, 16, 19, 26], .074, 330), ('back', [7, 0], .049, 440), ('start', [0, 7, 11, 14], .06, 440)]:
        c = Chip(name)
        c.arp(notes, step, base, bass=len(notes) >= 4)
        if name in ('finish', 'draw', 'match', 'knockout', 'flag_capture'):
            for i in range(0, len(notes), 2):
                c.tone('noise', 15000, 900, .08, .42, step * i, hold=2)
            hz = base * 2 ** (notes[-1] / 12)
            c.tone('tri', hz / 2, hz / 2, .34, .27, len(notes) * step, vibrato=.012,
                   adsr=(.01, .1, .6, .22))
        c.save(.096 if len(notes) >= 3 else 0)

    c = Chip('glide')
    c.tone('noise', 8200, 2600, .29, .65, adsr=(.045, .12, .7, .085))
    c.save()
    for name, colour in [('wind', 720), ('blizzard', 2350), ('rain', 13000)]:
        c = Chip(name)
        c.tone('noise', colour, colour, 4, .58, adsr=(.05, .1, 1, .05))
        if name == 'rain':
            for _ in range(175):
                c.tone('noise', 16000, 850, .037, c.rng.uniform(.25, .78), c.rng.uniform(.02, 3.94))
        else:
            c.tone('tri', 145, 178, 3.1, .034, .28, vibrato=.025, adsr=(1, .9, .4, 1))
            for i in range(len(c.data)):
                t = i / RATE
                c.data[i] *= .64 - .24 * math.cos(math.pi * t) + .12 * math.sin(4.5 * math.pi * t)
        c.save()


if __name__ == '__main__':
    bank()
