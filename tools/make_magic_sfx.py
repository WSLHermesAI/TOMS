"""make_magic_sfx.py -- the magic's sounds into assets/media/sfx (docs/gameplay/33_MAGIC.md §7), named in data/magic.json
(each spell's fx "castSound", "hitSound"), keys sfx.magic_<element>_cast / _hit in assets/media/resources.json:

  magic_thunder_cast   a crackling charge rising          magic_thunder_hit   a sharp crack and a rolling rumble
  magic_light_cast     a bright rising chord (bells)      magic_light_hit     a shimmering ring that opens
  magic_dark_cast      a low wavering hum, falling         magic_dark_hit      a deep swallowed thump and a hiss
  magic_poison_cast    bubbling, a sour wobble             magic_poison_hit    a wet splash and fizz

Synthesised (sines, noise, envelopes), mono 44.1 kHz OGG like the other sounds (tools/make_battle_sfx.py), made again by
running it:  python tools/make_magic_sfx.py [names...]
"""
import math
import os
import random
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'audio'))
import ogg  # noqa: E402
OUT = os.path.join(ROOT, 'assets', 'media', 'sfx')
RATE = 44100

rng = random.Random(1233)


def env(t, attack, decay):
    return min(1.0, t / max(attack, 1e-4)) * math.exp(-t / decay)


def noise():
    return rng.uniform(-1.0, 1.0)


class OnePole:
    """A one-pole low-pass, its state reset at t = 0 (each sound is made twice: for its peak, then to write)."""
    def __init__(self):
        self.y = 0.0

    def __call__(self, x, t, cutoff):
        if t == 0:
            self.y = 0.0
        a = 1.0 - math.exp(-2 * math.pi * cutoff / RATE)
        self.y += a * (x - self.y)
        return self.y


class Phase:
    """A sine whose frequency changes smoothly (the phase summed), reset at t = 0."""
    def __init__(self):
        self.p = 0.0

    def __call__(self, t, freq):
        if t == 0:
            self.p = 0.0
        self.p += 2 * math.pi * freq / RATE
        return math.sin(self.p)


LP = {k: OnePole() for k in ('tc', 'th', 'dh', 'pc', 'ph', 'ph2', 'dc')}
PH = {k: Phase() for k in ('tc', 'dc', 'dc2', 'pc', 'dh')}


def bell(t, start, freq, decay=0.5, vol=1.0):
    if t < start:
        return 0.0
    u = t - start
    return vol * env(u, 0.003, decay) * (0.7 * math.sin(2 * math.pi * freq * u) + 0.2 * math.sin(2 * math.pi * freq * 2.76 * u)
                                         + 0.1 * math.sin(2 * math.pi * freq * 5.4 * u))


def thunder_cast(t):   # a charge rising, crackles on it
    rise = min(1.0, t / 0.7)
    hum = 0.35 * rise * PH['tc'](t, 90 + 420 * rise * rise) * (0.6 + 0.4 * math.sin(2 * math.pi * 30 * t))
    crackle = 0.5 * rise * (noise() if rng.random() < 0.04 + 0.2 * rise else 0.0)
    return (hum + LP['tc'](crackle, t, 5000)) * (1.0 if t < 0.8 else math.exp(-(t - 0.8) / 0.08))


def thunder_hit(t):    # a crack, then a rumble rolling away
    crack = 0.9 * env(t, 0.0005, 0.03) * noise()
    rumble = 0.8 * env(t, 0.02, 0.35) * LP['th'](noise(), t, 160)
    return crack + 2.5 * rumble


def light_cast(t):     # bells climbing to a bright chord
    return 0.4 * (bell(t, 0.0, 784, 0.6) + bell(t, 0.12, 988, 0.6) + bell(t, 0.24, 1175, 0.7) + bell(t, 0.36, 1568, 0.9))


def light_hit(t):      # a shimmering ring opening
    shimmer = sum(math.sin(2 * math.pi * f * t + i) for i, f in enumerate((1760, 2217, 2637, 3136)))
    return 0.25 * env(t, 0.01, 0.4) * shimmer * (0.6 + 0.4 * math.sin(2 * math.pi * 11 * t)) + 0.4 * bell(t, 0.0, 1319, 0.5)


def dark_cast(t):      # a low hum wavering and falling, a breath of noise under it
    f = 140 * (0.6 ** min(1.0, t / 0.9))
    hum = 0.5 * PH['dc'](t, f * (1 + 0.03 * math.sin(2 * math.pi * 5 * t))) + 0.3 * PH['dc2'](t, f * 1.5)
    breath = 0.3 * LP['dc'](noise(), t, 600)
    return env(t, 0.15, 0.6) * (hum + breath)


def dark_hit(t):       # a deep swallowed thump, a hiss after
    thump = 0.9 * env(t, 0.004, 0.12) * PH['dh'](t, 120 * (0.4 ** min(1.0, t / 0.2)))
    hiss = 0.35 * (env(t - 0.08, 0.05, 0.25) if t > 0.08 else 0.0) * LP['dh'](noise(), t, 3000)
    return thump + hiss


def poison_cast(t):    # bubbling: short pitched blips, a sour wobble under
    bub = 0.0
    for i in range(9):
        s = 0.05 + i * 0.09
        if s <= t < s + 0.06:
            u = t - s
            bub += 0.4 * env(u, 0.002, 0.02) * math.sin(2 * math.pi * (300 + 90 * ((i * 7) % 5)) * (1 + 3 * u) * u)
    wob = 0.25 * env(t, 0.1, 0.5) * PH['pc'](t, 220 + 30 * math.sin(2 * math.pi * 6 * t))
    return bub + wob + 0.15 * LP['pc'](noise(), t, 800) * env(t, 0.05, 0.4)


def poison_hit(t):     # a wet splash, then fizz
    splash = 0.8 * env(t, 0.002, 0.08) * LP['ph'](noise(), t, 1400)
    fizz = 0.25 * env(t, 0.05, 0.5) * (noise() - LP['ph2'](noise(), t, 2500))
    return splash + fizz


SOUNDS = {
    'magic_thunder_cast': (1.0, thunder_cast), 'magic_thunder_hit': (1.1, thunder_hit),
    'magic_light_cast':   (1.4, light_cast),   'magic_light_hit':   (1.0, light_hit),
    'magic_dark_cast':    (1.3, dark_cast),    'magic_dark_hit':    (0.9, dark_hit),
    'magic_poison_cast':  (1.1, poison_cast),  'magic_poison_hit':  (1.0, poison_hit),
}


def write(name, length, fn):
    n = int(RATE * length)
    rng.seed(sum(map(ord, name)))   # the same noise both times: its peak is the written one's
    peak = max(abs(fn(i / RATE)) for i in range(n)) or 1.0
    rng.seed(sum(map(ord, name)))
    scale = min(1.0, 0.85 / peak)
    frames = b''.join(struct.pack('<h', int(max(-1.0, min(1.0, fn(i / RATE) * scale)) * 32767)) for i in range(n))
    ogg.pcm_to_ogg(os.path.join(OUT, name + '.ogg'), frames, RATE)


def main():
    only = set(sys.argv[1:])
    for name, (length, fn) in SOUNDS.items():
        if only and name not in only:
            continue
        write(name, length, fn)
        print('wrote', os.path.join('assets', 'media', 'sfx', name + '.ogg'))


if __name__ == '__main__':
    main()
