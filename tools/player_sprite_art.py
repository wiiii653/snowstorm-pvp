"""Editable native-pixel winter characters; no image libraries or external art.

Atlas layout is documented in assets/sprites/README.md and client/PlayerSprite.hpp.
Every pose is drawn at its final resolution, including the slide profiles.
"""
import math


class Canvas:
    def __init__(self, width=28, height=36):
        self.width, self.height = width, height
        self.rows = [['.'] * width for _ in range(height)]

    def box(self, x, y, width, height, color):
        assert 0 <= x and x + width <= self.width
        assert 0 <= y and y + height <= self.height
        for row in self.rows[y:y + height]:
            row[x:x + width] = [color] * width

    def stamp(self, x, y, rows):
        for dy, row in enumerate(rows):
            for dx, value in enumerate(row):
                if value != '.':
                    self.box(x + dx, y + dy, 1, 1, value)

    def pattern(self, mirror=False):
        return [''.join(row[::-1] if mirror else row) for row in self.rows]


def palette(player):
    colors = {
        'O': (28, 43, 65), 'B': (41, 58, 79), 'N': (48, 70, 94),
        'P': (93, 117, 141), 'S': (227, 160, 117), 'F': (250, 205, 158),
        'R': (215, 113, 96), 'W': (251, 254, 237), 'I': (169, 211, 215),
        'T': (77, 58, 58), 'J': (155, 112, 83),
    }
    colors.update(zip('HLDAYEG', (
        ((57, 132, 207), (104, 188, 233), (40, 88, 153), (158, 218, 238),
         (245, 192, 76), (179, 102, 52), (255, 227, 139)) if player == 0 else
        ((226, 111, 55), (255, 170, 82), (168, 77, 48), (255, 203, 120),
         (78, 160, 159), (42, 90, 109), (156, 221, 191))
    )))
    # Near-identical source keys distinguish the cap trim and its two-row stripe
    # from white mittens, snow, and coats. The client restores the classic shades.
    colors.update({'U': (250, 254, 237), 'V': (168, 211, 215),
                   'K': (colors['H'][0]-1, *colors['H'][1:]),
                   'M': (colors['L'][0]-1, *colors['L'][1:])})
    return colors


def boot(c, x, y, width=7):
    # Big rounded snow boots, with one small highlight instead of a bright sole.
    c.box(x+1, y, width-2, 1, 'O')
    c.box(x, y+1, width, 3, 'O')
    c.box(x+1, y+1, width-2, 2, 'B')
    c.box(x+1, y+1, min(3, width-2), 1, 'P')


def mitten(c, x, y):
    c.stamp(x, y, ['.OOO.', 'OWWWO', 'OWWWO', 'OWWIO', '.OOO.'])


def cap_key(value, y):
    if value in ('W', 'I'):
        return 'U' if value == 'W' else 'V'
    if y in (8, 9) and value in ('H', 'L'):
        return 'K' if value == 'H' else 'M'
    return value


def head(c, facing, player, bob=0, blink=False, sway=0, cheeky=False):
    # A lopsided bobble cap, broad cheeky face and tiny chin are the silhouette.
    # The two caps lean opposite ways; their faces remain readable at 1x.
    h = Canvas()
    h.stamp(5, 1, ['..WWWW..', '.WWWWWW.', 'WWWWWWWW', 'IWWWWWWW', 'IIWWWWWI', '.IIWWW..'])
    for y, left, right in [(6, 9, 18), (7, 7, 20), (8, 5, 22),
                           (9, 4, 23), (10, 3, 24), (11, 3, 24)]:
        h.box(left, y, right-left+1, 1, 'O')
        h.box(left+1, y, right-left-1, 1, 'H')
        h.box(left+2, y, min(6, right-left-3), 1, 'L')
    # A single chunky fold, kept deliberately as simple as the original hat.
    h.box(6, 8, 4, 2, 'L')
    h.box(22, 10, 2, 2, 'D')
    h.stamp(2, 12, ['.OWWWWWWWWWWWWWWWWWWWWO.',
                    'OWWWWWWWWWWWWWWWWWWWWWWO',
                    '.OIIWWWWWWWWWWWWWWWWIIO.'])
    for y, row in enumerate(h.rows[:15]):
        h.rows[y] = [cap_key(value, y) for value in row]
    if player:
        h.rows = [row[::-1] for row in h.rows]
    # Only the pompom moves sideways, a small delayed wobble over the hat.
    if sway:
        for y in range(6):
            row = h.rows[y]
            h.rows[y] = (['.']+row[:-1]) if sway>0 else (row[1:]+['.'])
    c.stamp(0, bob, h.pattern()[:15])
    c.stamp(4, 15+bob, [
        'OSFFFFFFFFFFFFFFFFSO', 'OSFFFFFFFFFFFFFFFFSO',
        '.SFFFFFFFFFFFFFFFFS.', '.OSFFFFFFFFFFFFFFSO.',
        '..OSFFFFFFFFFFFFSO..', '...OSFFFFFFFFFFSO...',
        '....OSFFFFFFFFSO....', '......OSSSSSSO......',
    ])
    if facing == 1:
        c.box(5, 15+bob, 18, 3, 'H')
        c.box(6, 18+bob, 16, 1, 'H')
        c.box(7, 19+bob, 14, 1, 'D')
        c.box(8, 20+bob, 12, 1, 'D')
        c.box(10, 21+bob, 8, 1, 'O')
        c.box(7, 15+bob, 4, 2, 'L')
    elif facing == 2:
        c.box(5, 15+bob, 7, 4, 'H')
        c.box(6, 15+bob, 3, 3, 'L')
        c.box(11, 16+bob, 1, 3, 'S')
        c.box(18, 16+bob, 2, 1 if blink else 3, 'O')
        if not blink:
            c.box(18, 16+bob, 1, 1, 'W')
        c.box(20, 18+bob, 3, 2, 'F')
        c.box(17, 19+bob, 2, 1, 'R')
        c.box(19, 21+bob, 2, 1, 'O')
        c.box(21, 20+bob, 1, 1, 'O')
        if cheeky:
            c.box(20, 21+bob, 1, 1, 'W')
    else:
        for x in (8, 18):
            c.box(x, 16+bob, 2, 1 if blink else 3, 'O')
            if blink:
                c.box(x-1, 17+bob, 1, 1, 'O')
            else:
                c.box(x, 16+bob, 1, 1, 'W')
        for x in (6, 20):
            c.box(x, 19+bob, 2, 1, 'R')
        c.box(13, 18+bob, 2, 2, 'S')
        c.box(13, 18+bob, 2, 1, 'F')
        if player == 0:
            c.stamp(11, 20+bob, ['OWWWWO', '.ORRO.'])
        else:
            c.box(11, 21+bob, 4, 1, 'O')
            c.box(15, 20+bob, 2, 1, 'O')
            c.box(9, 15+bob, 2, 1, 'O')
        if cheeky:
            c.box(11, 20+bob, 6, 2, 'O')
            c.box(12, 20+bob, 4, 1, 'W')


def standing(direction, frame, player, walk_frame=None):
    c = Canvas()
    facing = 2 if direction == 3 else direction
    step = walk_frame if walk_frame is not None else frame
    walking = step < 8
    swing = (0, 1, 2, 1, 0, -1, -2, -1)[step] if walking else 0
    bob = -1 if step in (1, 2, 5, 6) or frame == 9 else 0
    sway = (0, -1, -1, 0, 0, 1, 1, 0)[step] if walking else 0
    if 11 <= frame <= 13:
        bob = (-1, 0, 0)[frame-11]
        sway = (-1, 1, 0)[frame-11]
    # Tiny legs and broad boots make the body waddle, rather than march.
    if facing == 2:
        feet = [(8-swing, int(swing<0)*2), (16+swing, int(swing>0)*2)]
    else:
        feet = [(6-int(swing<0), max(0, swing)),
                (16+int(swing>0), max(0, -swing))]
    for foot, (x, lift) in enumerate(feet):
        c.box(x+2, 29-lift, 4, 4, 'O')
        c.box(x+3, 30-lift, 2, 2, 'N')
        width = 9 if walking and ((step == 0 and foot == 0) or
                                    (step == 4 and foot == 1)) else 8
        boot(c, x, 32-lift, width)
    # Scarf tail trails behind the body and flips with the waddling gait.
    c.stamp(0, 23+bob+int(swing>0), ['....OOO.', '..OOYYO.', 'OOYYYYO.', 'OYYEO...', '.OO.....'])
    for y, left, right in [(22, 9, 18), (23, 7, 20), (24, 5, 22),
                           (25, 4, 23), (26, 4, 23), (27, 4, 23),
                           (28, 4, 23), (29, 5, 22), (30, 6, 21),
                           (31, 7, 20), (32, 9, 18)]:
        if frame == 9 and 24 <= y <= 30:
            left, right = left-1, right+1
        c.box(left, y+bob, right-left+1, 1, 'O')
        c.box(left+1, y+bob, right-left-1, 1, 'H')
        if y<28:
            c.box(left+2, y+bob, min(4, right-left-3), 1, 'L')
        c.box(right-1, y+bob, 1, 1, 'D')
    # Sleeves bend inward, with big mittens held ready for a snowball fight.
    if facing == 2:
        hands = [(3, 25+bob+swing//2), (21, 24+bob-swing//2)]
    else:
        hands = [(1, 25+bob+swing//2), (22, 22+bob-swing//2)]
    for hand_index, (x, y) in enumerate(hands):
        if 18 <= frame <= 21 or (11 <= frame <= 13 and hand_index == 1):
            continue
        c.stamp(x, y-2, ['.OOO.', 'OHHHO', 'OLHHO', 'OHHDO', '.WW..'])
        mitten(c, x, y+1)
    c.box(7, 22+bob, 15, 2, 'Y')
    c.box(8, 22+bob, 13, 1, 'G')
    if facing != 1:
        knot = 18 if facing == 2 else (11 if player == 0 else 15)
        c.box(knot, 24+bob, 3, 6, 'Y')
        c.box(knot, 24+bob, 1, 5, 'G')
        c.box(knot, 28+bob, 3, 1, 'E')
        c.box(7, 29+bob, 3, 1, 'L')
    else:
        c.box(9, 29+bob, 9, 1, 'D')
    head(c, facing, player, bob, frame == 10, sway, 11<=frame<=13)
    if 11 <= frame <= 13:
        phase = frame-11
        if facing == 2:
            c.box(21, 24+phase+bob, 6-phase, 4, 'O')
            c.box(22, 25+phase+bob, 4-phase, 2, 'H')
            mitten(c, (23, 21, 20)[phase], (20, 24, 25)[phase]+bob)
        elif facing == 1:
            c.box(21, 19+phase*2+bob, 5, 8-phase, 'O')
            c.box(22, 20+phase*2+bob, 3, 5-phase, 'H')
            mitten(c, 21, 17+phase*2+bob)
        else:
            c.box(21, 25+bob, 6, 4, 'O')
            c.box(22, 26+bob, 4, 2, 'H')
            mitten(c, (21, 18, 20)[phase], (25, 27, 25)[phase]+bob)
    if 18 <= frame <= 21:
        lift = (0, 2, 3, 1)[frame-18]
        for x in (1, 23):
            c.box(x, 16-lift, 4, 12, 'O')
            c.box(x+1, 17-lift, 2, 10, 'H')
            mitten(c, x-1, 12-lift)
    if frame == 17:
        for x in (6, 18):
            c.box(x, 20, 4, 7, 'O')
            c.box(x+1, 21, 2, 5, 'H')
        mitten(c, 7, 16)
        mitten(c, 16, 16)
    return c.pattern(direction == 3)


def crouch(direction, depth, player):
    c = Canvas()
    boot(c, 4, 32, 9)
    boot(c, 16, 32, 9)
    c.stamp(3, 26, [
        '....OOOOOOOOOO....', '..OOHHHHLLLLHHOO..', '.OHHHHHLLLLHHHHHO.',
        'OHHHHHHHHHHHHHHHHO', 'OHHHHHHHHHHHHHHHDO', '.OHHHHHHHHHHHHHDO.',
        '..OOOOOOOOOOOOOO..',
    ])
    h = Canvas()
    head(h, 1, player)
    c.stamp(0, 4+depth, h.pattern()[:23])
    c.box(8, 27+depth, 12, 2, 'Y')
    for x in (5, 19):
        c.box(x, 27, 4, 5, 'O')
        c.box(x+1, 27, 2, 4, 'H')
        mitten(c, x, 25+depth)
    return c.pattern(direction == 3)


def polygon(c, points, color):
    # Hard-edged native-pixel polygons, no antialiasing or runtime rotation.
    for y in range(min(p[1] for p in points), max(p[1] for p in points)+1):
        intersections = []
        for (x1, y1), (x2, y2) in zip(points, points[1:]+points[:1]):
            if min(y1, y2) <= y+0.5 < max(y1, y2):
                intersections.append(x1+(y+0.5-y1)*(x2-x1)/(y2-y1))
        intersections.sort()
        for a, b in zip(intersections[::2], intersections[1::2]):
            left, right = math.ceil(a-0.5), math.ceil(b-0.5)
            if right > left:
                c.box(left, y, right-left, 1, color)


def slide_profile(frame, player):
    c = Canvas(48, 48)
    lift = (5, 2, 0, 0, 3, 6)[frame]
    tuck = (6, 3, 0, 0, 4, 8)[frame]
    lean = (8, 4, 0, -1, 4, 8)[frame]
    # Bent trailing knee folds underneath the hip; only the leading leg extends.
    polygon(c, [(25,30),(30,32),(30,35),(23,40),(14,39),(14,35),(22,35)], 'O')
    polygon(c, [(25,32),(28,33),(28,35),(22,38),(16,37),(23,36)], 'N')
    boot(c, 12, 35, 8)
    polygon(c, [(24,31),(30,31),(35,33),(43-tuck,33),(44-tuck,38),(34-tuck//2,38),(27,36),(23,35)], 'O')
    polygon(c, [(26,32),(30,33),(35,34),(42-tuck,34),(42-tuck,36),(34-tuck//2,36),(27,35)], 'N')
    c.box(40-tuck, 33, 2, 4, 'I')
    c.stamp(42-tuck, 29, ['.OOO.', 'OBBBO', 'OBPBO', 'OBBBO', 'OBBBO', 'OBBBO', 'OBBBO', '.OOOO', '..III'])
    # The rear hand braces against the snow behind the hip.
    polygon(c, [(13+lean,24-lift),(16+lean,27-lift),(9,31),(9,36),(5,36),(5,29)], 'O')
    polygon(c, [(13+lean,26-lift),(14+lean,27-lift),(7,31),(7,35),(6,30)], 'H')
    mitten(c, 5, 35)
    polygon(c, [(12+lean,22-lift),(19+lean,23-lift),(24,28),(30,32),(28,36),(23,36),(16,32),(11+lean,27-lift)], 'O')
    polygon(c, [(13+lean,24-lift),(19+lean,24-lift),(23,29),(28,33),(27,35),(23,34),(17,31),(13+lean,27-lift)], 'H')
    polygon(c, [(14+lean,24-lift),(18+lean,24-lift),(22,29),(20,30),(16,28)], 'L')
    c.stamp(3, 23-lift+int(frame == 3), ['..OOOYYOO', '.OYYYYYYO', 'OYYEO....'])
    # Front arm balances the tackle, away from the bracing arm and tucked leg.
    polygon(c, [(21,26),(25,24),(31,26),(30,29),(25,28),(23,30)], 'O')
    polygon(c, [(22,27),(25,25),(29,27),(29,28),(25,27),(24,29)], 'H')
    mitten(c, 29, 25+int(frame == 3))
    h = Canvas()
    head(h, 2, player, cheeky=True)
    c.stamp(lean, 5-lift, h.pattern()[:23])
    c.box(13+lean, 26-lift, 8, 2, 'Y')
    c.box(13+lean, 26-lift, 8, 1, 'G')
    return c.pattern()


def slide_overhead(frame, player):
    c = Canvas(48, 48)
    lean = (2, 1, 0, -1, 1, 2)[frame]
    tuck = (5, 2, 0, 0, 3, 6)[frame]
    # Asymmetric tackle viewed from above, never two straight parallel legs.
    polygon(c, [(20,25),(24,28),(18,34),(10,32),(10,28),(17,29)], 'O')
    polygon(c, [(20,27),(22,28),(17,32),(12,31),(12,30),(17,31)], 'N')
    boot(c, 10, 28, 8)
    polygon(c, [(23,25),(29,26),(29,33),(31,40-tuck),(24,42-tuck),(23,34)], 'O')
    polygon(c, [(25,27),(27,28),(27,33),(29,39-tuck),(25,39-tuck)], 'N')
    boot(c, 23, 39-tuck, 9)
    # Braced rear arm and raised balancing arm form a readable triangular pose.
    polygon(c, [(15,17),(17,21),(9,25),(7,29),(3,27),(6,22)], 'O')
    polygon(c, [(15,19),(15,21),(8,24),(6,27),(5,26),(7,23)], 'H')
    mitten(c, 4, 26)
    polygon(c, [(23,18),(29,16),(34,19),(32,23),(27,21),(25,23)], 'O')
    polygon(c, [(24,19),(29,18),(32,20),(31,21),(27,20),(25,22)], 'H')
    mitten(c, 32, 18+int(frame == 3))
    polygon(c, [(12+lean,16),(20+lean,14),(27,20),(30,27),(25,31),(19,28),(13+lean,23)], 'O')
    polygon(c, [(14+lean,17),(20+lean,16),(25,21),(28,26),(25,29),(20,26),(15+lean,22)], 'H')
    polygon(c, [(14+lean,18),(18+lean,17),(23,23),(20,24),(16+lean,21)], 'L')
    c.box(16+lean, 18, 9, 2, 'Y')
    c.box(20+lean, 19, 3, 5, 'Y')
    # A broad domed cap with the same floppy pompom, viewed from above.
    pom = 9+lean if player == 0 else 21+lean
    c.stamp(pom, 1, ['..UUUU..', '.UUUUUU.', 'UUUUUUUU',
                      'VUUUUUUU', 'VVUUUUUV', '.VVUUU..'])
    for y, left, right in [(5, 13, 21), (6, 11, 23), (7, 9, 25),
                           (8, 8, 26), (9, 7, 27), (10, 7, 27),
                           (11, 7, 27), (12, 7, 27), (13, 8, 26),
                           (14, 9, 25), (15, 11, 23), (16, 13, 21)]:
        c.box(left+lean, y, right-left+1, 1, 'O')
        c.box(left+lean+1, y, right-left-1, 1, 'U')
        if right-left>=6:
            c.box(left+lean+2, y, right-left-3, 1, cap_key('H', y))
            c.box(left+lean+3, y, min(4, right-left-4), 1, cap_key('L', y))
    return c.pattern()


def diagonal_pose(pattern, degrees):
    # Bake nearest-pixel diagonals; the renderer never rotates or filters art.
    size = len(pattern)
    middle = (size - 1) / 2
    angle = math.radians(degrees)
    cosine, sine = math.cos(angle), math.sin(angle)
    result = []
    for y in range(size):
        row = []
        for x in range(size):
            dx, dy = x - middle, y - middle
            sx = round(cosine * dx + sine * dy + middle)
            sy = round(-sine * dx + cosine * dy + middle)
            row.append(pattern[sy][sx] if 0 <= sx < size and 0 <= sy < size else '.')
        result.append(''.join(row))
    return result


def knockout(direction, phase, player):
    if phase == 0:
        return crouch(direction, 1, player)
    c = Canvas()
    # Boots poke out of a snow cushion; the cap bounces once before settling.
    boot(c, 2, 30, 8)
    boot(c, 18, 29, 8)
    c.stamp(1, 29, ['.....IIIIIIIIIII..........',
                    '..IIIWWWWWWWWWWWIII.......',
                    '.IWWWWWWWWWWWWWWWWWII.....',
                    'IWWWWWWWWWWWWWWWWWWWWII...',
                    '.IIIIIIIIIIIIIIIIIIII....'])
    h = Canvas()
    head(h, 1, player)
    cap_y = (0, 8, 12, 15)[phase]
    c.stamp(0, cap_y, h.pattern()[:15])
    if phase < 3:
        c.box(3, 24, 2, 2, 'W')
        c.box(24, 22, 2, 2, 'W')
    return c.pattern(direction == 3)


def generate_players(png, draw):
    pixels = [(0, 0, 0, 0)] * (112 * 3384)
    for player in range(2):
        for frame in range(47):
            for direction in range(4):
                if 11 <= frame < 35:
                    pattern = standing(direction, 11 + (frame - 11) // 8, player, (frame - 11) % 8)
                elif 35 <= frame <= 37:
                    pattern = crouch(direction, frame - 35, player)
                elif frame >= 43:
                    pattern = standing(direction, 18+frame-43, player)
                elif frame >= 39:
                    pattern = knockout(direction, frame - 39, player)
                else:
                    pattern = standing(direction, 17 if frame == 38 else frame, player)
                draw(pixels, 112, direction * 28, (player * 47 + frame) * 36,
                     pattern, palette(player))
    png('players.png', 112, 3384, pixels)
    pixels = [(0, 0, 0, 0)] * (384 * 576)
    for player in range(2):
        for frame in range(6):
            top, side = slide_overhead(frame, player), slide_profile(frame, player)
            poses = (top, [line[::-1] for line in reversed(top)],
                     side, [line[::-1] for line in side],
                     *(diagonal_pose(top, angle) for angle in (-45, 45, 135, -135)))
            for direction, pattern in enumerate(poses):
                draw(pixels, 384, direction * 48, (player * 6 + frame) * 48,
                     pattern, palette(player))
    png('players_slide.png', 384, 576, pixels)
