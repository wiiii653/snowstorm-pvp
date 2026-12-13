"""Static festive cover. Rows correspond to the projected footprints in ArenaArt.hpp."""


def generate_cover(png):
    sheet = [(0, 0, 0, 0)] * (108 * 54 * 8)
    ink, shadow, wood, honey = '252942', '68394b', 'ae5941', 'ed9b52'
    snow, frost, red, glow = 'fffcef', 'acd9f5', 'ce304a', 'ffdc61'
    for row, (w, d) in enumerate([(80, 30), (53, 30), (80, 20), (107, 10),
                                   (27, 41), (53, 20), (107, 10), (27, 41)]):
        def box(x, y, width, height, color):
            assert 0 <= x <= x + width <= w and 0 <= y <= y + height <= d + 12
            rgba = (*bytes.fromhex(color), 255)
            for j in range(height):
                p = (row * 54 + y + j) * 108 + x
                sheet[p:p + width] = [rgba] * width

        box(0, 0, w, d + 12, ink)
        box(1, 1, w - 2, d + 10, shadow)
        box(2, d + 1, w - 4, 8, wood)
        if row < 3:
            # Peppermint eaves, overlapping shingles, icicles and warm mullioned windows.
            box(1, 1, w - 2, d - 2, red)
            for y in range(3, d - 3, 4):
                box(1, y, w - 2, 1, '8e254a')
                for x in range(3 + y % 8, w - 6, 9):
                    box(x, y + 1, 5, 1, 'ff7764')
            box(1, 1, w - 2, 3, snow)
            box(1, d - 5, w - 2, 5, frost)
            box(1, d - 5, w - 2, 3, snow)
            for x in range(2, w - 6, 9):
                box(x, 3, 5, 1 + x % 4, frost)
                box(x, d - 5, 4, 2 + x % 5, snow)
            for x in (2, w - 6):
                box(x, 1, 4, d + 9, snow)
                for y in range(2, d + 6, 6):
                    for i in range(4):
                        box(x + i, y + i, 1, 2, red)
            for x in (9, w - 21):
                box(x, d + 1, 12, 9, shadow)
                box(x + 1, d + 2, 10, 6, glow)
                box(x + 1, d + 2, 10, 2, snow)
                box(x + 5, d + 2, 2, 6, wood)
                box(x, d + 5, 12, 1, wood)
                box(x, d + 9, 12, 1, frost)
            box(w // 2 - 4, d + 1, 9, 10, '235361')
            box(w // 2 + 2, d + 6, 1, 2, glow)
            box(w - 18, 2, 8, 8, shadow)
            box(w - 19, 1, 10, 3, frost)
            box(w - 19, 1, 10, 2, snow)
        elif row < 5:
            # Planks and four capped mooring posts.
            box(1, 1, w - 2, d - 1, '925246')
            for x in range(2, w - 6, 6):
                box(x, 1, 5, d - 1, 'd58959')
                box(x, 1, 1, d - 1, 'ffd590')
            box(1, d + 2, w - 2, 7, '385477')
            box(1, d + 3, w - 2, 2, '6386a1')
            for x in (2, w - 8):
                for y in (1, d - 2):
                    box(x, y, 6, 12, ink)
                    box(x + 1, y, 3, 10, wood)
                    box(x, y + 4, 6, 2, glow)
                    box(x, y, 6, 3, frost)
                    box(x, y, 6, 2, snow)
        elif row == 5:
            for x in (2, 27):
                box(x, 2, 24, 17, wood)
                for y in range(16):
                    for offset in (y, 15 - y):
                        box(x + offset, 2 + y, 8, 1, honey)
                box(x, d + 1, 24, 9, shadow)
                box(x + 1, d + 2, 22, 6, wood)
                box(x + 10, 1, 4, d + 9, red)
                box(x + 11, 1, 1, d + 9, 'ff8769')
                box(x + 9, d + 1, 6, 4, glow)
        else:
            # Rollers, brass rails and red end stops.
            box(1, 1, w - 2, d - 1, '26475d')
            box(1, d + 1, w - 2, 8, '226268')
            for x in range(3, w - 4, 8):
                box(x, d + 3, 4, 4, ink)
                box(x + 1, d + 3, 2, 2, glow)
            if w > d:
                for x in range(4, w - 5, 6):
                    box(x, 2, 4, d - 3, '7399af')
                    box(x, 2, 1, d - 3, frost)
                for y in (1, d - 1):
                    box(1, y, w - 2, 2, honey)
            else:
                for y in range(3, d - 4, 5):
                    box(2, y, w - 4, 3, '7399af')
                    box(2, y, w - 4, 1, frost)
                for x in (1, w - 3):
                    box(x, 1, 2, d, honey)
            for x in (1, w - 5):
                for y in (1, d - 4):
                    box(x, y, 4, 4, red)
                    box(x, y, 4, 1, snow)
    png('arena_cover.png', 108, 54 * 8, sheet)
