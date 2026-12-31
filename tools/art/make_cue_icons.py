#!/usr/bin/env python3
"""make_cue_icons.py -- draws the pictures of the battle's prompts (docs/gameplay/27 §2.7), from code, no AI:

    assets/media/ui/battle/way_<look>.png      which way to swipe (points right; the game turns it): white, gold, red, green, grey, violet
    assets/media/ui/battle/tap_<look>.png      a hint that only wants a click (the twin daggers): white, gold, green, grey
    assets/media/ui/battle/cue_disc.png        the crest behind the way to dodge; cue_disc_bad.png: swiped wrong
    assets/media/ui/battle/cue_shield.png      guard now
    assets/media/ui/battle/rune_ring.png       the ring that closes on the monster; rune_ring_bad.png, rune_ring_good.png: the tap's answer
    assets/media/ui/battle/rune_core.png       what it closes on
    assets/media/ui/battle/gem_on.png, gem_off.png   a tap or a wave, done or to come
    assets/media/ui/battle/bow_target.png      the bow's target; bow_cross.png, bow_cross_on.png the aim; bow_ring.png, bow_ring_full.png
                                               the pull's strength; bow_arrow.png the arrow on the string (points right)
    assets/media/ui/battle/finger.png          the hand that shows the first pull

    python tools/art/make_cue_icons.py [--sheet D:/.../sheet.png]     # --sheet: all of them on a dark ground, to look at
"""
import argparse
import math
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[2] / 'assets' / 'media' / 'ui' / 'battle'
SS = 4   # drawn larger, then scaled down: smooth edges
MADE = {}

GOLD = ((255, 246, 200), (255, 196, 70), (150, 84, 14))       # light, middle, deep
WHITE = ((255, 255, 255), (206, 232, 255), (70, 118, 190))
RED = ((255, 226, 210), (255, 92, 70), (130, 14, 24))
GREEN = ((236, 255, 226), (110, 230, 130), (18, 104, 62))
GREY = ((222, 226, 238), (150, 158, 182), (66, 72, 96))
VIOLET = ((250, 240, 255), (196, 150, 255), (86, 44, 160))
BLUE = ((236, 250, 255), (96, 182, 255), (20, 66, 160))


def blank(s):
    return Image.new('RGBA', (s * SS, s * SS), (0, 0, 0, 0))


def mask_of(s, draw):
    m = Image.new('L', (s * SS, s * SS), 0)
    draw(ImageDraw.Draw(m))
    return m


def paint(mask, colours, across=False):
    """The mask filled light to deep, from the top (or the left)."""
    w, h = mask.size
    a, b, c = colours
    line = Image.new('RGB', (1, 256))
    for k in range(256):
        t = k / 255
        p, q, u = (a, b, t * 2) if t < 0.5 else (b, c, t * 2 - 1)
        line.putpixel((0, k), tuple(int(p[i] + (q[i] - p[i]) * u) for i in range(3)))
    box = mask.getbbox() or (0, 0, w, h)
    if across:
        shade = line.rotate(90, expand=True).resize((box[2] - box[0], box[3] - box[1]))
    else:
        shade = line.resize((box[2] - box[0], box[3] - box[1]))
    full = Image.new('RGB', (w, h), b)
    full.paste(shade, box[:2])
    out = full.convert('RGBA')
    out.putalpha(mask)
    return out


def flat(mask, colour, alpha=255):
    out = Image.new('RGBA', mask.size, colour + (0,))
    out.putalpha(mask.point(lambda v: v * alpha // 255))
    return out


def grown(mask, px):
    return mask.filter(ImageFilter.GaussianBlur(px * SS / 2)).point(lambda v: min(255, max(0, (v - 40) * 6)))


def glow(mask, colour, blur, strength=1.0):
    g = mask.filter(ImageFilter.GaussianBlur(blur * SS)).point(lambda v: min(255, int(v * strength)))
    return flat(g, colour)


def stack(*layers):
    img = layers[0]
    for x in layers[1:]:
        img = Image.alpha_composite(img, x)
    return img


def save(name, img):
    fade = Image.new('L', img.size, 0)   # a glow never ends in a straight edge
    ImageDraw.Draw(fade).rectangle((4 * SS, 4 * SS, img.width - 4 * SS, img.height - 4 * SS), fill=255)
    img.putalpha(ImageChops.multiply(img.getchannel('A'), fade.filter(ImageFilter.GaussianBlur(2 * SS))))
    img = img.resize((img.width // SS, img.height // SS), Image.LANCZOS)
    img.save(OUT / name)
    MADE[name] = img


def pts(points):
    return [(x * SS, y * SS) for x, y in points]


def disc(d, c, r, fill=255):
    d.ellipse(((c[0] - r) * SS, (c[1] - r) * SS, (c[0] + r) * SS, (c[1] + r) * SS), fill=fill)


def ring_mask(s, r1, r0):
    c = (s / 2, s / 2)

    def draw(d):
        disc(d, c, r1)
        disc(d, c, r0, 0)
    return mask_of(s, draw)


# ---- which way ----

def way(name, colours, halo):
    """A blade of light: a swept head with a waist, two streaks of speed behind it; it points right."""
    s = 128

    def head(d):
        d.polygon(pts([(116, 64), (74, 22), (70, 26), (84, 50), (40, 55), (40, 73), (84, 78), (70, 102), (74, 106)]), fill=255)

    def streaks(d):
        d.polygon(pts([(34, 56), (34, 72), (10, 64)]), fill=255)
        d.polygon(pts([(66, 38), (62, 46), (22, 41)]), fill=200)
        d.polygon(pts([(66, 90), (62, 82), (22, 87)]), fill=200)

    def shine(d):
        d.polygon(pts([(106, 62), (78, 33), (90, 54), (46, 58), (46, 62)]), fill=255)
    h, t = mask_of(s, head), mask_of(s, streaks)
    both = ImageChops.lighter(h, t)
    save(name, stack(blank(s), glow(both, halo, 7, 1.5), flat(grown(both, 5), (16, 14, 34), 235), paint(t, colours), paint(h, colours),
                     flat(mask_of(s, shine).filter(ImageFilter.GaussianBlur(SS)), (255, 255, 255), 150)))


def tap(name, colours, halo):
    """A hint that only wants a click: a full dot in a broken ring, the mark a finger leaves."""
    s = 128
    c = (s / 2, s / 2)
    gaps = mask_of(s, lambda d: [d.polygon(pts([c, (64 + math.cos(a - 0.2) * 90, 64 + math.sin(a - 0.2) * 90), (64 + math.cos(a + 0.2) * 90, 64 + math.sin(a + 0.2) * 90)]), fill=255)
                                 for a in (math.pi / 4 + k * math.pi / 2 for k in range(4))])
    ring = ImageChops.subtract(ring_mask(s, 50, 39), gaps)
    dot = mask_of(s, lambda d: disc(d, c, 23))
    both = ImageChops.lighter(ring, dot)
    shine = mask_of(s, lambda d: disc(d, (57, 55), 8))
    save(name, stack(blank(s), glow(both, halo, 6, 1.3), flat(grown(both, 4), (12, 14, 36), 235), paint(both, colours), flat(shine, (255, 255, 255), 170)))


def crest(name, edge, inside, halo):
    """The dark crest behind a way: a gold rim, four points, a soft light in the middle."""
    s = 160
    c = (s / 2, s / 2)

    def star(d):
        for k in range(4):
            a = math.pi / 4 + k * math.pi / 2
            tip = (c[0] + math.cos(a) * 77, c[1] + math.sin(a) * 77)
            side = [(c[0] + math.cos(a + q) * 60, c[1] + math.sin(a + q) * 60) for q in (-0.16, 0.16)]
            d.polygon(pts([tip, side[0], side[1]]), fill=255)
    plate = mask_of(s, lambda d: disc(d, c, 62))
    rim = ImageChops.lighter(ring_mask(s, 65, 58), mask_of(s, star))
    thin = ring_mask(s, 53, 51.6)
    light = mask_of(s, lambda d: disc(d, c, 26)).filter(ImageFilter.GaussianBlur(14 * SS))
    save(name, stack(blank(s), glow(rim, halo, 7, 1.3), flat(plate, (13, 13, 32), 222), flat(ImageChops.multiply(light, plate), inside, 170),
                     flat(grown(rim, 2.5), (20, 12, 8), 200), paint(rim, edge), flat(thin, edge[1], 150)))


def shield():
    s = 160

    def body(k):
        def draw(d):
            c, top = 80, 22
            out = []
            for i in range(41):   # the outline: a flat brow with a peak, sides curving to the point
                t = i / 40
                x = 52 * k * (1 - max(0.0, (t - 0.35) / 0.65) ** 2.1)
                out.append((x, 80 + ((top + 10) + t * 108 - 80) * k))
            peak = (c, 80 + (top - 80) * k)
            d.polygon(pts([peak] + [(c + x, y) for x, y in out] + [(c - x, y) for x, y in reversed(out)]), fill=255)
        return mask_of(s, draw)
    whole, inner, face = body(1.0), body(0.86), body(0.80)
    half = mask_of(s, lambda d: d.rectangle(pts([(80, 0), (160, 160)]), fill=255))

    def star(d):
        out = []
        for k in range(8):
            a = -math.pi / 2 + k * math.pi / 4
            r = 28 if k % 2 == 0 else 9
            out.append((80 + math.cos(a) * r, 74 + math.sin(a) * r))
        d.polygon(pts(out), fill=255)
    m = mask_of(s, star)
    save('cue_shield.png', stack(blank(s), glow(whole, (80, 170, 255), 8, 1.4), flat(grown(whole, 4), (12, 14, 36), 235), paint(whole, GOLD), flat(inner, (30, 20, 20)),
                                 paint(face, BLUE), flat(ImageChops.multiply(face, half), (8, 20, 80), 90), glow(m, (255, 255, 255), 4), paint(m, GOLD)))


# ---- the tap's ring ----

def runes(s, r, n, size, turn=0.0):
    """Small signs round a circle, each a few strokes (made up; they say nothing)."""
    signs = [[((-1, 1), (0, -1)), ((0, -1), (1, 1))], [((-1, -1), (-1, 1)), ((-1, 0), (1, -1)), ((-1, 0), (1, 1))], [((0, -1), (0, 1)), ((-1, 0), (1, 0))],
             [((-1, -1), (1, -1)), ((1, -1), (-1, 1)), ((-1, 1), (1, 1))], [((0, -1), (1, 0)), ((1, 0), (0, 1)), ((0, 1), (-1, 0)), ((-1, 0), (0, -1))],
             [((-1, 1), (-1, -1)), ((-1, -1), (1, 1)), ((1, 1), (1, -1))]]

    def draw(d):
        for k in range(n):
            a = turn + k * math.tau / n
            cx, cy = s / 2 + math.cos(a) * r, s / 2 + math.sin(a) * r
            for p, q in signs[k % len(signs)]:
                ends = []
                for x, y in (p, q):
                    x, y = x * size * 0.6, y * size
                    b = a + math.pi / 2
                    ends.append((cx + x * math.cos(b) - y * math.sin(b), cy + x * math.sin(b) + y * math.cos(b)))
                d.line(pts(ends), fill=255, width=int(2.6 * SS))
    return mask_of(s, draw)


def rune_ring(name, colours, halo):
    s = 256
    c = s / 2
    outer, inner = ring_mask(s, 120, 114), ring_mask(s, 94, 91.5)
    band = ring_mask(s, 114, 94)

    def claws(d):   # four points toward the middle: where it will close
        for k in range(4):
            a = k * math.pi / 2
            tip = (c + math.cos(a) * 74, c + math.sin(a) * 74)
            side = [(c + math.cos(a + q) * 95, c + math.sin(a + q) * 95) for q in (-0.10, 0.10)]
            d.polygon(pts([tip, side[0], side[1]]), fill=255)
    lines = ImageChops.lighter(ImageChops.lighter(outer, inner), mask_of(s, claws))
    signs = runes(s, 104, 24, 5.4)
    save(name, stack(blank(s), glow(lines, halo, 6, 1.6), flat(band, (14, 10, 30), 120), flat(grown(lines, 2.5), (18, 10, 20), 190), paint(lines, colours),
                     glow(signs, halo, 3, 1.3), flat(signs, colours[0])))


def rune_core():
    s = 128
    c = (64, 64)

    def star(d):
        out = []
        for k in range(16):
            a = -math.pi / 2 + k * math.pi / 8
            r = (44 if k % 4 == 0 else 26) if k % 2 == 0 else 14
            out.append((64 + math.cos(a) * r, 64 + math.sin(a) * r))
        d.polygon(pts(out), fill=255)
    m, r = mask_of(s, star), ring_mask(s, 56, 52)
    save('rune_core.png', stack(blank(s), glow(ImageChops.lighter(m, r), (255, 180, 60), 6, 1.4), flat(mask_of(s, lambda d: disc(d, c, 52)), (14, 10, 30), 110),
                                flat(grown(r, 2), (30, 14, 6), 180), paint(r, GOLD), paint(m, GOLD), flat(mask_of(s, lambda d: disc(d, c, 7)), (255, 255, 255))))


def gem(name, colours, halo, lit):
    s = 48
    whole = mask_of(s, lambda d: d.polygon(pts([(24, 6), (42, 24), (24, 42), (6, 24)]), fill=255))
    face = mask_of(s, lambda d: d.polygon(pts([(24, 11), (37, 24), (24, 37), (11, 24)]), fill=255))
    top = mask_of(s, lambda d: d.polygon(pts([(24, 11), (37, 24), (24, 24), (11, 24)]), fill=255))
    save(name, stack(blank(s), glow(whole, halo, 4, 1.8 if lit else 0.5), flat(grown(whole, 2), (12, 10, 28), 230), paint(whole, GOLD if lit else GREY), paint(face, colours),
                     flat(top, (255, 255, 255), 110 if lit else 30)))


# ---- the bow ----

def bow_target():
    """A round of painted wood: gold rim, red, white, red, a gold middle with a star; four studs."""
    s = 256
    c = (128, 128)
    rim = ring_mask(s, 118, 107)
    img = stack(blank(s), glow(rim, (255, 90, 60), 6, 1.2), flat(grown(rim, 4), (22, 10, 14), 220))
    for r, colours in ((108, RED), (84, ((255, 255, 250), (240, 228, 206), (190, 160, 130))), (60, RED), (36, GOLD)):
        m = mask_of(s, lambda d: disc(d, c, r))
        img = stack(img, flat(m, (40, 12, 16)), paint(mask_of(s, lambda d: disc(d, c, r - 1.6)), colours))
    veil = mask_of(s, lambda d: disc(d, (100, 90), 76)).filter(ImageFilter.GaussianBlur(26 * SS))   # light from the upper left
    img = stack(img, flat(ImageChops.multiply(veil, mask_of(s, lambda d: disc(d, c, 106))), (255, 255, 255), 46), paint(rim, GOLD))
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2
        at = (128 + math.cos(a) * 112.5, 128 + math.sin(a) * 112.5)
        img = stack(img, flat(mask_of(s, lambda d: disc(d, at, 8.5)), (60, 26, 8)), paint(mask_of(s, lambda d: disc(d, at, 7)), WHITE))

    def star(d):
        out = []
        for k in range(8):
            a = -math.pi / 2 + k * math.pi / 4
            r = 26 if k % 2 == 0 else 8
            out.append((128 + math.cos(a) * r, 128 + math.sin(a) * r))
        d.polygon(pts(out), fill=255)
    m = mask_of(s, star)
    img = stack(img, flat(grown(m, 2), (120, 50, 10), 200), flat(m, (255, 252, 236)))
    save('bow_target.png', img)


def bow_cross(name, colours, halo, tight):
    """Four darts round an open middle, a thin ring: nothing hides what is aimed at."""
    s = 128
    c = 64
    near, far = (12, 40) if tight else (18, 48)

    def darts(d):
        for k in range(4):
            a = k * math.pi / 2
            u, v = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
            d.polygon(pts([(c + u[0] * near, c + u[1] * near), (c + u[0] * far + v[0] * 7, c + u[1] * far + v[1] * 7),
                           (c + u[0] * (far - 7), c + u[1] * (far - 7)), (c + u[0] * far - v[0] * 7, c + u[1] * far - v[1] * 7)]), fill=255)
    m = ImageChops.lighter(mask_of(s, darts), ring_mask(s, 31, 28.4))
    m = ImageChops.lighter(m, mask_of(s, lambda d: disc(d, (c, c), 3.6)))
    save(name, stack(blank(s), glow(m, halo, 5, 1.7), flat(grown(m, 3), (16, 10, 24), 220), paint(m, colours)))


def bow_ring(name, colours, halo, teeth):
    """The pull's strength: a fine double ring, with points of light when full."""
    s = 160
    m = ImageChops.lighter(ring_mask(s, 62, 57.5), ring_mask(s, 51, 49.4))

    def flames(d):
        for k in range(teeth):
            a = k * math.tau / teeth
            tip = (80 + math.cos(a) * 75, 80 + math.sin(a) * 75)
            side = [(80 + math.cos(a + q) * 61, 80 + math.sin(a + q) * 61) for q in (-0.13, 0.13)]
            d.polygon(pts([tip, side[0], side[1]]), fill=255)
    m = ImageChops.lighter(m, mask_of(s, flames))
    save(name, stack(blank(s), glow(m, halo, 6, 1.7), flat(grown(m, 2.5), (20, 10, 14), 170), paint(m, colours)))


def bow_arrow():
    """An arrow lying on the string, its point to the right."""
    w, h = 256 * SS, 64 * SS

    def m(points):
        k = Image.new('L', (w, h), 0)
        ImageDraw.Draw(k).polygon(pts(points), fill=255)
        return k
    shaft = m([(26, 29.5), (212, 29.5), (212, 34.5), (26, 34.5)])
    head = m([(250, 32), (206, 14), (216, 32), (206, 50)])
    f1, f2 = m([(16, 32), (6, 14), (46, 14), (64, 30)]), m([(16, 32), (6, 50), (46, 50), (64, 34)])
    whole = ImageChops.lighter(ImageChops.lighter(shaft, head), ImageChops.lighter(f1, f2))
    base = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    save('bow_arrow.png', stack(base, glow(whole, (255, 190, 70), 5, 1.5), flat(grown(whole, 3), (24, 12, 8), 220), paint(shaft, ((255, 226, 170), (190, 120, 60), (96, 50, 22))),
                                paint(f1, RED), paint(f2, RED), paint(head, WHITE)))


def finger():
    s = 96
    hand = mask_of(s, lambda d: (d.rounded_rectangle(pts([(38, 14), (52, 62)]), 7 * SS, fill=255), d.rounded_rectangle(pts([(50, 38), (62, 66)]), 6 * SS, fill=255),
                                 d.rounded_rectangle(pts([(60, 42), (71, 68)]), 5.5 * SS, fill=255), d.rounded_rectangle(pts([(38, 48), (71, 86)]), 10 * SS, fill=255),
                                 d.polygon(pts([(24, 52), (32, 47), (46, 64), (46, 82), (38, 78)]), fill=255)))
    press = ring_mask(s, 19, 16)
    press = ImageChops.offset(press, int((45 - 48) * SS), int((20 - 48) * SS))
    save('finger.png', stack(blank(s), glow(press, (120, 220, 255), 3, 1.6), flat(press, (190, 240, 255)), flat(grown(hand, 5), (20, 18, 44), 240), paint(hand, WHITE)))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--sheet', default='')
    a = p.parse_args()
    way('way_white.png', WHITE, (120, 190, 255))
    way('way_gold.png', GOLD, (255, 170, 50))
    way('way_red.png', RED, (255, 60, 40))
    way('way_green.png', GREEN, (70, 230, 120))
    way('way_grey.png', GREY, (90, 100, 140))
    way('way_violet.png', VIOLET, (170, 110, 255))
    tap('tap_white.png', WHITE, (120, 190, 255))
    tap('tap_gold.png', GOLD, (255, 170, 50))
    tap('tap_green.png', GREEN, (70, 230, 120))
    tap('tap_grey.png', GREY, (90, 100, 140))
    crest('cue_disc.png', GOLD, (50, 90, 220), (255, 170, 50))
    crest('cue_disc_bad.png', RED, (200, 30, 30), (255, 50, 30))
    shield()
    rune_ring('rune_ring.png', GOLD, (255, 170, 50))
    rune_ring('rune_ring_bad.png', RED, (255, 50, 30))
    rune_ring('rune_ring_good.png', GREEN, (90, 255, 140))
    rune_core()
    gem('gem_on.png', GOLD, (255, 190, 70), True)
    gem('gem_off.png', ((90, 96, 130), (46, 50, 84), (20, 22, 46)), (90, 110, 180), False)
    bow_target()
    bow_cross('bow_cross.png', WHITE, (120, 200, 255), False)
    bow_cross('bow_cross_on.png', GOLD, (255, 180, 50), True)
    bow_ring('bow_ring.png', BLUE, (90, 180, 255), 0)
    bow_ring('bow_ring_full.png', GOLD, (255, 120, 30), 12)
    bow_arrow()
    finger()
    if a.sheet:
        sheet = Image.new('RGBA', (1080, 900), (70, 58, 78, 255))
        x = y = tall = 0
        for name, img in MADE.items():
            if x + img.width > sheet.width:
                x, y, tall = 0, y + tall, 0
            sheet.alpha_composite(img, (x, y))
            x, tall = x + img.width, max(tall, img.height)
        sheet.convert('RGB').save(a.sheet)
    print('written:', len(MADE), 'pictures,', sum((OUT / n).stat().st_size for n in MADE) // 1024, 'KB')


if __name__ == '__main__':
    main()
