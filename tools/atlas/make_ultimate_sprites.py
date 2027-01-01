"""make_ultimate_sprites.py -- the sprites of the bosses' ultimates (docs/gameplay/56_BOSS_ULTIMATES.md): the signs of light on the ground
(sign_*, 192 px) and what flies (64 px and more), white with soft alpha: an emitter's colour tints them.

    python tools/atlas/make_ultimate_sprites.py <OUT_DIR>
    atlaspack add art_raw/atlas/ultimate.atlasproj <OUT_DIR> --replace
    atlaspack build art_raw/atlas/ultimate.atlasproj

Needs Pillow. Drawn four times as big and made smaller; no chance in it, so making them again gives the same pixels.
"""
import math
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

BIG = 4


class Sheet:
    """A drawing in -1..1, the middle 0, 0, y down: lines and shapes of light."""

    def __init__(self, size, tall=None):
        self.w, self.h = size * BIG, (tall or size) * BIG
        self.u = size * BIG / 2
        self.im = Image.new('L', (self.w, self.h), 0)
        self.d = ImageDraw.Draw(self.im)

    def p(self, x, y):
        return (self.w / 2 + x * self.u, self.h / 2 + y * self.u)

    def line(self, pts, width=.02, close=False, a=255):
        pts = [self.p(*q) for q in pts]
        if close:
            pts.append(pts[0])
        w = max(1, round(width * self.u))
        self.d.line(pts, fill=a, width=w, joint='curve')
        for q in pts:
            self.d.ellipse([q[0] - w / 2, q[1] - w / 2, q[0] + w / 2, q[1] + w / 2], fill=a)

    def poly(self, pts, a=255):
        self.d.polygon([self.p(*q) for q in pts], fill=a)

    def ring(self, r, width=.02, x=0, y=0, a=255, arc=None):
        self.line([(x + r * math.cos(t), y + r * math.sin(t)) for t in turn(72, *(arc or (0, 360)))], width, a=a)

    def disc(self, r, x=0, y=0, a=255, ry=None):
        ry = ry or r
        (ax, ay), (bx, by) = self.p(x - r, y - ry), self.p(x + r, y + ry)
        self.d.ellipse([ax, ay, bx, by], fill=a)

    def done(self, glow=.05, strength=.75, soft=0.0):
        im = self.im.filter(ImageFilter.GaussianBlur(soft * self.u)) if soft else self.im
        if glow:
            halo = im.filter(ImageFilter.GaussianBlur(glow * self.u)).point(lambda v: min(255, int(v * strength * 1.6)))
            im = ImageChops.lighter(im, halo)
        im = im.resize((self.w // BIG, self.h // BIG), Image.LANCZOS)
        out = Image.new('RGBA', im.size, (255, 255, 255, 0))
        out.putalpha(im)
        return out


def turn(n, a=0, b=360):
    return [math.radians(a + (b - a) * i / n) for i in range(n + 1)]


def around(n, r, start=-90):
    return [(r * math.cos(math.radians(start + 360 * i / n)), r * math.sin(math.radians(start + 360 * i / n))) for i in range(n)]


# ---- the signs: two rings with their own marks, and in the middle the boss's

def frame(s, marks, long=.07, dots=0):
    s.ring(.92, .022)
    s.ring(.80, .010, a=200)
    for x, y in around(marks, 1):
        s.line([(x * .80, y * .80), (x * (.80 + long), y * (.80 + long))], .014, a=230)
    for x, y in around(dots, .70):
        s.disc(.025, x, y)


def rune(s):
    frame(s, 24)
    for start in (-90, 90):
        s.line(around(3, .74, start), .02, True)
    s.ring(.34, .016)
    for k, (x, y) in enumerate(around(6, .54, -60)):
        s.line([(x - .04, y + .07), (x - .04, y - .07), (x + .05, y - .02 if k % 2 else y + .03), (x - .04, y + .02)], .014)
    s.line([(0, -.24), (0, .24)], .03)
    s.line([(-.13, -.09), (0, -.24), (.13, -.09)], .03)
    s.line([(-.13, .12), (.13, 0)], .024)


def eye(s):
    frame(s, 36, .05, 12)
    for side in (-1, 1):
        s.line([(x / 20, side * .34 * math.cos(x / 20 * math.pi / 1.3)) for x in range(-13, 14)], .028)
    s.ring(.25, .024)
    s.disc(.11, ry=.19)
    for i in range(9):
        a = math.radians(-150 + 15 * i)
        s.line([(.44 * math.cos(a) * 1.1, .44 * math.sin(a)), (.58 * math.cos(a) * 1.1, .58 * math.sin(a))], .014)


def hexes(s):
    s.line(around(6, .94), .024, True)
    s.line(around(6, .84), .010, True, 200)
    for cx, cy in [(0, 0)] + around(6, .485, 0):
        s.line([(cx + x, cy + y) for x, y in around(6, .25)], .018, True)
        s.disc(.05, cx, cy, 210)


def flower(s):
    frame(s, 20, .05)
    for i in range(8):
        a = math.radians(45 * i)
        petal = []
        for t in range(21):
            k = t / 20
            r, w = .16 + .52 * k, .15 * math.sin(math.pi * k)
            petal.append((r, w))
        both = petal + [(r, -w) for r, w in reversed(petal)]
        s.line([(r * math.cos(a) - w * math.sin(a), r * math.sin(a) + w * math.cos(a)) for r, w in both], .016, True)
    s.ring(.14, .022)
    s.disc(.06)


def sun(s):
    frame(s, 12, .09)
    s.ring(.30, .030)
    s.ring(.22, .012, a=210)
    for i, (x, y) in enumerate(around(16, 1)):
        r, w = (.70 if i % 2 == 0 else .52), .055
        s.poly([(x * .35 - y * w, y * .35 + x * w), (x * r, y * r), (x * .35 + y * w, y * .35 - x * w)], 235)
    s.disc(.09)


def star(s):
    frame(s, 10, .10)
    pts = around(5, .78)
    s.line([pts[i * 2 % 5] for i in range(5)], .024, True)
    s.ring(.30, .014)
    s.line([(x * .30, y * .30) for x, y in [around(5, 1, 90)[i * 2 % 5] for i in range(5)]], .014, True)


def skull_shape(s, k=1.0, x=0, y=0):
    s.disc(.40 * k, x, y - .10 * k, 225, .38 * k)
    s.poly([(x - .22 * k, y + .15 * k), (x + .22 * k, y + .15 * k), (x + .18 * k, y + .48 * k), (x - .18 * k, y + .48 * k)], 225)
    for side in (-1, 1):
        s.disc(.115 * k, x + side * .165 * k, y - .05 * k, 0, .13 * k)
    s.poly([(x, y + .08 * k), (x - .06 * k, y + .20 * k), (x + .06 * k, y + .20 * k)], 0)
    for i in (-1, 0, 1):
        s.line([(x + i * .09 * k, y + .30 * k), (x + i * .09 * k, y + .48 * k)], .02 * k, a=0)


def skull(s):
    frame(s, 13, .06, 13)
    skull_shape(s, 1.15)


def snow(s):
    frame(s, 6, .10, 18)
    for i in range(6):
        a = math.radians(60 * i - 90)
        c, n = math.cos(a), math.sin(a)
        s.line([(0, 0), (.74 * c, .74 * n)], .026)
        for r, w in ((.30, .14), (.48, .17), (.62, .10)):
            for side in (-1, 1):
                b = a + side * math.radians(55)
                s.line([(r * c, r * n), (r * c + w * math.cos(b), r * n + w * math.sin(b))], .020)
    s.line(around(6, .16), .018, True)


def chart(s):
    frame(s, 60, .04)
    s.ring(.58, .008, a=150)
    s.ring(.34, .008, a=150)
    for x, y in around(4, .80):
        s.line([(0, 0), (x, y)], .006, a=120)
    pts = [(-.62, -.10), (-.38, -.34), (-.12, -.22), (.10, -.46), (.36, -.30), (.30, .02), (.56, .24), (.22, .46), (-.16, .30), (-.42, .48)]
    s.line(pts, .012, a=210)
    s.line([pts[2], pts[5], pts[8]], .010, a=180)
    for i, (x, y) in enumerate(pts):
        r = .05 if i % 3 else .085
        s.poly([(x, y - r), (x + r * .25, y - r * .25), (x + r, y), (x + r * .25, y + r * .25), (x, y + r), (x - r * .25, y + r * .25), (x - r, y), (x - r * .25, y - r * .25)])


def clock(s):
    s.ring(.92, .026)
    s.ring(.70, .010, a=200)
    for i, (x, y) in enumerate(around(60, 1)):
        big = i % 5 == 0
        s.line([(x * .88, y * .88), (x * (.74 if big else .82), y * (.74 if big else .82))], .026 if big else .010)
    s.line([(0, .10), (0, -.60)], .030)
    s.line([(-.08, .05), (.36, -.22)], .042)
    s.disc(.06)
    s.ring(.40, .008, a=170, arc=(-90, 150))


def mask_shape(s, k=1.0, a=235):
    s.poly([(x * k, y * k) for x, y in [(-.5, -.35), (-.2, -.43), (0, -.36), (.2, -.43), (.5, -.35), (.52, -.02), (.34, .34), (0, .58), (-.34, .34), (-.52, -.02)]], a)
    for side in (-1, 1):
        s.poly([(side * x * k, y * k) for x, y in [(.10, -.06), (.24, -.17), (.40, -.10), (.26, .02)]], 0)
    s.line([(-.20 * k, .25 * k), (0, .33 * k), (.24 * k, .20 * k)], .035 * k, a=0)


def mask(s):
    frame(s, 7, .10, 21)
    mask_shape(s, 1.05)


def crown(s):
    frame(s, 16, .06)
    s.poly([(-.50, .28), (-.58, -.22), (-.28, .02), (0, -.44), (.28, .02), (.58, -.22), (.50, .28)], 230)
    s.poly([(-.50, .34), (.50, .34), (.50, .44), (-.50, .44)], 255)
    for x, y in ((-.58, -.27), (0, -.50), (.58, -.27)):
        s.disc(.06, x, y)
    for x in (-.26, 0, .26):
        s.disc(.045, x, .18, 0)


def moon(s):
    frame(s, 28, .05)
    s.disc(.52)
    s.disc(.46, .22, -.10, 0)
    s.ring(.64, .010, a=200)
    for x, y, r in ((.34, -.18, .09), (.20, .22, .06), (.46, .20, .05)):
        s.poly([(x, y - r), (x + r * .2, y - r * .2), (x + r, y), (x + r * .2, y + r * .2), (x, y + r), (x - r * .2, y + r * .2), (x - r, y), (x - r * .2, y - r * .2)])


def note_shape(s, k=1.0, x=0, y=0):
    s.disc(.17 * k, x - .22 * k, y + .40 * k, ry=.13 * k)
    s.disc(.17 * k, x + .34 * k, y + .30 * k, ry=.13 * k)
    s.line([(x - .07 * k, y + .38 * k), (x - .07 * k, y - .42 * k)], .05 * k)
    s.line([(x + .49 * k, y + .28 * k), (x + .49 * k, y - .52 * k)], .05 * k)
    s.poly([(x - .09 * k, y - .44 * k), (x + .51 * k, y - .56 * k), (x + .51 * k, y - .38 * k), (x - .09 * k, y - .26 * k)])


def note(s):
    for i in range(5):
        s.ring(.94 - .065 * i, .010, a=230)
    for i, (x, y) in enumerate(around(9, 1)):
        r = .94 - .065 * (i * 2 % 5)
        s.disc(.045, x * r, y * r)
    note_shape(s, .85, -.1, .03)


def twin(s):
    frame(s, 2, .12, 30)
    s.ring(.62, .016)
    s.poly([(.62 * math.cos(t), .62 * math.sin(t)) for t in turn(30, 90, 270)] + [(.31 * math.cos(t), -.31 + .31 * math.sin(t)) for t in turn(20, -90, 90)]
           + [(-.31 * math.sin(t), .31 - .31 * math.cos(t)) for t in turn(20, 0, 180)], 190)
    s.disc(.09, 0, -.31, 255)
    s.disc(.09, 0, .31, 0)
    s.ring(.09, .02, 0, .31)


def cross(s):
    frame(s, 8, .09)
    for a in (45, 135):
        c, n = math.cos(math.radians(a)), math.sin(math.radians(a))
        s.poly([(c * -.72, n * -.72), (c * -.42 - n * .05, n * -.42 + c * .05), (c * .60 - n * .05, n * .60 + c * .05), (c * .74, n * .74), (c * .60 + n * .05, n * .60 - c * .05), (c * -.42 + n * .05, n * -.42 - c * .05)])
        s.line([(c * -.42 - n * .16, n * -.42 + c * .16), (c * -.42 + n * .16, n * -.42 - c * .16)], .035)
    s.ring(.50, .010, a=180)


def bell(s):
    frame(s, 18, .06)
    for r in (.62, .70):
        s.ring(r, .010, a=190, arc=(200, 340))
        s.ring(r, .010, a=190, arc=(20, 160))
    s.poly([(-.44, .28), (-.34, .12), (-.28, -.18), (-.14, -.36), (0, -.40), (.14, -.36), (.28, -.18), (.34, .12), (.44, .28)], 235)
    s.line([(-.46, .31), (.46, .31)], .05)
    s.disc(.08, 0, .42)
    s.ring(.06, .03, 0, -.46)


def mouth(s):
    frame(s, 11, .06)
    for k in range(18):
        a = math.radians(20 * k)
        c, n = math.cos(a), math.sin(a)
        r = .36 if k % 2 else .24
        s.poly([(.66 * c - .10 * n, .66 * n + .10 * c), (r * c, r * n), (.66 * c + .10 * n, .66 * n - .10 * c)], 240)
    s.ring(.68, .03)


def gear_shape(s, k=1.0, teeth=12, hole=.26):
    pts = []
    for i in range(teeth):
        a = 360 / teeth * i
        for da, r in ((-.30, .62), (-.20, .78), (.20, .78), (.30, .62)):
            t = math.radians(a + da * 360 / teeth)
            pts.append((r * k * math.cos(t), r * k * math.sin(t)))
    s.poly(pts, 225)
    s.disc(.46 * k, a=0)
    for x, y in around(5, .5 * k):
        s.line([(0, 0), (x, y)], .09 * k, a=225)
    s.disc(hole * k, a=225)
    s.disc(.11 * k, a=0)


def gear(s):
    s.ring(.95, .020)
    gear_shape(s, 1.12, 14)


def coin(s):
    frame(s, 48, .05)
    s.ring(.62, .03)
    s.ring(.54, .010, a=200)
    s.line([(-.20, -.20), (.20, -.20), (.20, .20), (-.20, .20)], .036, True)
    for x, y in around(8, .40, 0):
        s.disc(.035, x, y)


SIGNS = {'rune': rune, 'eye': eye, 'hex': hexes, 'flower': flower, 'sun': sun, 'star': star, 'skull': skull, 'snow': snow, 'chart': chart, 'clock': clock,
         'mask': mask, 'crown': crown, 'moon': moon, 'note': note, 'twin': twin, 'cross': cross, 'bell': bell, 'mouth': mouth, 'gear': gear, 'coin': coin}


# ---- what flies

def bee(s):
    for side in (-1, 1):
        s.disc(.34, side * .38, -.30, 130, .20)
    s.disc(.46, 0, .10, 255, .32)
    for x in (-.16, .06, .26):
        s.line([(x, -.22), (x, .42)], .09, a=60)
    s.disc(.17, -.48, .06, 255)


def spore(s):
    s.disc(.34, a=200)
    for x, y in around(12, 1):
        s.line([(x * .3, y * .3), (x * .74, y * .74)], .03, a=170)
        s.disc(.06, x * .78, y * .78)


def shard(s):
    s.poly([(-.10, -.95), (.24, -.25), (.16, .90), (-.28, .10)], 190)
    s.poly([(-.10, -.95), (.24, -.25), (.16, .90), (.02, -.15)], 255)


def page(s):
    s.poly([(-.62, -.72), (.50, -.80), (.64, .70), (-.50, .80)], 215)
    for i in range(6):
        y = -.48 + .19 * i
        s.line([(-.42 + .02 * i, y), ((.40 if i % 3 else .18) + .02 * i, y - .06)], .05, a=70)


def small_skull(s):
    skull_shape(s, 1.7, 0, -.05)


def flake(s):
    for i in range(6):
        a = math.radians(60 * i - 90)
        c, n = math.cos(a), math.sin(a)
        s.line([(0, 0), (.86 * c, .86 * n)], .09)
        for side in (-1, 1):
            b = a + side * math.radians(55)
            s.line([(.48 * c, .48 * n), (.48 * c + .28 * math.cos(b), .48 * n + .28 * math.sin(b))], .07)


def small_gear(s):
    gear_shape(s, 1.18, 9)


def small_mask(s):
    mask_shape(s, 1.6)


def bat(s):
    for side in (-1, 1):
        s.poly([(0, -.10), (side * .30, -.42), (side * .96, -.34), (side * .80, .02), (side * .60, -.06), (side * .46, .20), (side * .28, .06), (0, .30)], 245)
    s.disc(.15, 0, -.06, ry=.28)
    for side in (-1, 1):
        s.poly([(side * .03, -.26), (side * .13, -.48), (side * .15, -.18)])


def small_note(s):
    note_shape(s, 1.5, -.2, .05)


def petal(s):
    s.poly([(.48 * math.sin(math.pi * k / 20) * (1 if side > 0 else -1) * (1 - .25 * k / 20), -.85 + 1.7 * k / 20) for side in (1, -1) for k in (range(21) if side > 0 else range(20, -1, -1))], 225)
    s.line([(0, -.6), (.04, .7)], .03, a=140)


def small_coin(s):
    s.disc(.80, a=185)
    s.ring(.74, .10)
    s.line([(-.22, -.22), (.22, -.22), (.22, .22), (-.22, .22)], .09, True)


def leaf(s):
    s.poly([(0, -.95), (.34, -.45), (.40, .05), (.20, .55), (0, .78), (-.20, .55), (-.40, .05), (-.34, -.45)], 215)
    s.line([(0, -.8), (0, .96)], .05)
    for i in range(4):
        y = -.45 + .3 * i
        for side in (-1, 1):
            s.line([(0, y + .14), (side * .26, y - .05)], .03, a=130)


def feather(s):
    s.poly([(.06, -.95), (.26, -.50), (.24, .10), (.06, .52), (-.12, .46), (-.26, -.05), (-.16, -.60)], 215)
    s.line([(.06, -.9), (-.02, .95)], .045)
    s.line([(.22, .02), (.06, .14)], .05, a=0)
    s.line([(-.24, -.16), (-.02, .02)], .04, a=0)


def card(s):
    s.poly([(-.55, -.80), (.55, -.80), (.55, .80), (-.55, .80)], 235)
    s.line([(-.44, -.69), (.44, -.69), (.44, .69), (-.44, .69)], .04, True, 90)
    s.poly([(0, -.36), (.24, 0), (0, .36), (-.24, 0)], 70)


def thorn(s):   # rises out of the ground, its tip up
    s.poly([(-.34, .98), (-.20, .20), (.04, -.50), (.20, -.98), (.22, -.30), (.16, .30), (.30, .98)], 235)
    s.line([(-.08, .9), (.10, -.2), (.19, -.85)], .05, a=130)
    for x, y, side in ((-.18, .30, -1), (.17, .05, 1)):
        s.poly([(x, y - .12), (x + side * .34, y - .30), (x, y + .16)], 235)


def slash(s):   # a cut: a thin crescent of light along x
    up, low = [], []
    for i in range(33):
        k = i / 32
        x, b = -.98 + 1.96 * k, math.sin(math.pi * k)
        up.append((x, .20 - .34 * b))
        low.append((x, .20 - .20 * b + .03 * b))
    s.poly(up + low[::-1])


def crack(s):   # the ground broken open
    for i, (x, y) in enumerate(around(7, 1, 13)):
        n = (-y, x)
        pts = [(0, 0)]
        for k, off in ((.28, .07), (.5, -.08), (.74, .06), (.97, -.02)):
            o = off * (1 if i % 2 else -1)
            pts.append((x * k + n[0] * o, y * k + n[1] * o))
        for a, b, w in zip(pts, pts[1:], (.09, .07, .045, .02)):
            s.line([a, b], w)
        s.line([pts[2], (pts[2][0] + n[0] * .22 + x * .12, pts[2][1] + n[1] * .22 + y * .12)], .03)


def bolt(s):   # lightning, straight down
    pts = [(.10, -3.9), (-.22, -2.9), (.18, -2.3), (-.30, -1.3), (.24, -.7), (-.16, .2), (.30, .9), (-.10, 1.9), (.20, 2.6), (0, 3.9)]
    s.line(pts, .14)
    s.line([pts[3], (-.72, -.4), (-.60, .3)], .06, a=200)
    s.line([pts[6], (.74, 1.7), (.62, 2.3)], .06, a=200)


def rock(s):
    s.poly([(-.72, .30), (-.60, -.38), (-.10, -.78), (.46, -.58), (.78, -.02), (.54, .56), (-.14, .76)], 235)
    s.poly([(-.60, -.38), (-.10, -.78), (.06, -.18), (-.24, .10)], 255)
    s.line([(.06, -.18), (.78, -.02)], .05, a=120)
    s.line([(.06, -.18), (-.14, .76)], .05, a=140)


def fangs(s):   # one row of teeth, the points down
    for i in range(7):
        x = -.84 + .28 * i
        long = .62 if i in (1, 5) else .36
        s.poly([(x - .14, -.42), (x + .14, -.42), (x + .02, -.42 + long * 1.3)], 245)
    s.line([(-.98, -.44), (.98, -.44)], .08)


def rays(s):   # a burst of light
    for i, (x, y) in enumerate(around(18, 1)):
        r = (.98, .62, .80)[i % 3]
        s.poly([(-y * .035, x * .035), (x * r, y * r), (y * .035, -x * .035)], 210)
    s.disc(.16)


FLIES = {'bee': bee, 'spore': spore, 'shard': shard, 'page': page, 'skull': small_skull, 'snow': flake, 'gear': small_gear, 'mask': small_mask, 'bat': bat,
         'note': small_note, 'petal': petal, 'coin': small_coin, 'leaf': leaf, 'feather': feather, 'card': card, 'rock': rock}


def column():   # a pillar of light, soft at its sides and its top
    im = Image.new('RGBA', (48, 192), (255, 255, 255, 0))
    px = im.load()
    for y in range(192):
        for x in range(48):
            side = 1 - abs(x + .5 - 24) / 24
            core = max(0, 1 - abs(x + .5 - 24) / 7)
            v = (side ** 2.2 * .55 + core * .45) * min(1, y / 70) * min(1, (192 - y) / 10)
            px[x, y] = (255, 255, 255, round(255 * v))
    return im


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 3
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    made = {}
    for name, f in SIGNS.items():
        s = Sheet(192)
        f(s)
        made['sign_' + name] = s.done(.035, .55)
    for name, f in FLIES.items():
        s = Sheet(56)
        f(s)
        made[name] = s.done(.10, .35)
    for name, f, size, tall in (('thorn', thorn, 96, None), ('slash', slash, 160, 48), ('crack', crack, 160, None), ('bolt', bolt, 48, 192), ('fangs', fangs, 144, 96), ('rays', rays, 128, None)):
        s = Sheet(size, tall)
        f(s)
        made[name] = s.done(.06, .6, .006)
    made['column'] = column()
    for name, im in made.items():
        im.save(os.path.join(out, name + '.png'))
    print('wrote %d sprites to %s' % (len(made), out))
    return 0


if __name__ == '__main__':
    sys.exit(main())
