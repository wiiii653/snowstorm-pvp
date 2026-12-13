#!/usr/bin/env python3
"""Build a native sheet of wind-sculpted snow tiles with the Python standard library."""
from math import sin
from pathlib import Path
from random import Random
import struct
import zlib

rng = Random(2601)
width, height = 640, 280
palette = [bytes.fromhex(c) for c in (
    '99c7ef', 'add5f2', 'c3e3f7', 'd4eef9', 'e2f8ff', 'f4ffff', 'faffff')]
pixels = [[3] * width for _ in range(height)]


def stroke(x, y, length, color):
    for i in range(length):
        pixels[y % height][(x + i) % width] = color


# Broad underlying ridges cross tile boundaries.
for y in range(height):
    for x in range(width):
        wave = sin(x * .046 + y * .14) + sin(y * .27 - x * .014)
        pixels[y][x] += round(wave * .45)


def tile(left, top):
    # A scalloped wind lip, a shorter echo, then windblown crystals.
    x, y = left + rng.randrange(64), top + rng.randrange(40)
    for n in range(rng.randrange(1, 4)):
        length = rng.randrange(8, 24)
        for i in range(length):
            crest = y + round(sin(i * 3 / length) * 2 - i * .12)
            stroke(x + i, crest, 1, 5)
            if 1 < i < length - 2:
                stroke(x + i, crest + 1, 1, 1)
        x += rng.randrange(-8, 13)
        y += rng.randrange(3, 6)
    for _ in range(10):
        x, y = left + rng.randrange(64), top + rng.randrange(40)
        stroke(x, y, rng.randrange(1, 5), rng.choice([1, 2, 4, 5]))
    if rng.randrange(3):
        stroke(x - 1, y, 3, 6)
        stroke(x, y - 1, 1, 6)
        stroke(x, y + 1, 1, 6)
        stroke(x + 1, y + 1, 1, 0)


for row in range(7):
    for column in range(10):
        tile(column * 64, row * 40)


def chunk(tag, data):
    return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))


raw = b''.join(b'\0' + b''.join(palette[i] for i in row) for row in pixels)
png = (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
       + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))
(Path(__file__).resolve().parents[1] / 'assets/terrain/snowfield.png').write_bytes(png)
