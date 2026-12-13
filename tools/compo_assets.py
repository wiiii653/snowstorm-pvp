"""Render Snowstorm's competition soundtrack and native snowfield into a staging tree."""
from array import array
from functools import lru_cache
from math import exp, pi, sin, tanh
from pathlib import Path
import random
import struct
import sys
import wave
import zlib

RATE = 22050
TAU = 2 * pi


@lru_cache(maxsize=256)
def voice(kind, note, length):
    """Render one tracker instrument. Pitch is a MIDI note number."""
    rng = random.Random(note)
    frequency = 440 * 2 ** ((note - 69) / 12)
    pcm = array('f')
    for i in range(length):
        t = i / RATE
        phase = TAU * frequency * t
        envelope = min(1, i / 65, (length - i) / 220)
        if kind == 'kick':
            value = sin(TAU * (49*t + 2.8*(1-exp(-45*t)))) * exp(-16*t)
        elif kind == 'snare':
            value = (.72*rng.uniform(-1, 1) + .28*sin(TAU*190*t)) * exp(-21*t)
        elif kind == 'hat':
            value = rng.uniform(-1, 1) * exp(-67*t)
        elif kind == 'bass':
            value = tanh(1.6*sin(phase) + .43*sin(phase*2)) * exp(-3*t)
        elif kind == 'bell':
            value = sin(phase + 1.2*sin(phase*3)*exp(-9*t)) * exp(-5*t)
        elif kind == 'lead':
            phase += .065*sin(TAU*5*t)
            value = (.75*sin(phase) + .22*sin(phase*3) + .13*sin(phase*5)) * exp(-1.9*t)
        else:
            value = (sin(phase) + .4*sin(phase*2)) * exp(-17*t)
        pcm.append(envelope * value)
    return pcm


# Each bar gives the bass, broken chord, and a response to the opening motif.
BARS = [
    (38, (62, 66, 69, 76), (78, 81, 85, 83)),
    (33, (61, 64, 69, 71), (81, 76, 73, 76)),
    (35, (59, 62, 66, 69), (78, 74, 78, 81)),
    (31, (59, 62, 67, 69), (83, 81, 79, 74)),
    (40, (64, 67, 71, 74), (76, 79, 83, 86)),
    (35, (62, 66, 71, 73), (85, 81, 78, 74)),
    (31, (62, 67, 71, 76), (79, 83, 81, 76)),
    (33, (61, 64, 69, 74), (73, 76, 81, 85)),
]


def soundtrack(path, fast):
    # Whole samples per sixteenth. Ring mixing carries echoes over the loop seam.
    step = 2400 if fast else 3150
    bars = 32 if fast else 16
    size = step * 16 * bars
    mix = array('f', [0]) * size

    def play(offset, instrument, pitch, duration, gain):
        start = (bar * 16 + offset) * step
        for i, sample in enumerate(voice(instrument, pitch, duration * step)):
            mix[(start+i) % size] += gain * sample

    for bar in range(bars):
        part = bar // 8
        root, chord, motif = BARS[(bar + (2 if fast else 0)) % 8]
        quiet = fast and part == 2 and bar % 8 < 4
        for beat in range(4):
            play(beat*4, 'bass', root, 3, .46)
            if fast and not quiet:
                play(beat*4+3, 'bass', root+12, 1, .24)
            if not quiet and (fast or beat % 2 == 0):
                play(beat*4, 'kick', 36, 3, .68)
            if beat % 2 and not quiet:
                play(beat*4, 'snare', 38, 2, .40)
            play(beat*4+2, 'hat', 42+beat, 1, .19)
        for pos in range(0, 16, 1 if fast and not quiet else 2):
            pitch = chord[(0, 2, 1, 3, 2, 1, 0, 1)[pos % 8 if fast else pos//2]]
            play(pos, 'pluck', pitch, 2, .17)
        if part % 2 and bar % 2:
            motif = motif[::-1]
        for pos, pitch in zip((0, 3, 6, 12) if fast else (0, 6, 8, 12), motif):
            play(pos, 'lead' if fast and not quiet else 'bell', pitch, 3 if fast else 6, .32)
            play(pos+3, 'bell', pitch, 4, .085)
            if part % 2 and pos == 6:
                play(10, 'bell', chord[2]+12, 3, .2)
    gain = 29000 / max(map(abs, mix))
    pcm = array('h', (round(x*gain) for x in mix))
    if sys.byteorder != 'little':
        pcm.byteswap()
    with wave.open(str(path), 'wb') as out:
        out.setparams((1, 2, RATE, 0, 'NONE', 'uncompressed'))
        out.writeframes(pcm.tobytes())


def snowfield(path):
    """Native pixel drifts, ice seams and flecks, without imported textures."""
    rng = random.Random(653)
    rows = []
    for y in range(280):
        row = bytearray([0])
        for x in range(640):
            v = y + 6*sin(x*.032 + y*.05) + 2*sin(x*.09-y*.04)
            h = sin(v*.21) + .6*sin(x*.074 + v*.49) + .4*sin(x*.022 - y*.33)
            shade = round(h*2)*3 + rng.choice((-2, 0, 0, 0, 2))
            if rng.randrange(120) == 0:
                shade += rng.choice((-13, 14))
            row.extend((211+shade, 231+shade//2, 244+shade//3))
        rows.append(row)

    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag+data))

    path.write_bytes(b'\x89PNG\r\n\x1a\n' +
                     chunk(b'IHDR', struct.pack('>IIBBBBB', 640, 280, 8, 2, 0, 0, 0)) +
                     chunk(b'IDAT', zlib.compress(b''.join(rows), 9)) + chunk(b'IEND', b''))


if __name__ == '__main__':
    dest = Path(sys.argv[1])
    dest.mkdir(parents=True, exist_ok=False)
    soundtrack(dest / 'winter-bell.wav', False)
    soundtrack(dest / 'arcade.wav', True)
    snowfield(dest / 'snowfield.png')
