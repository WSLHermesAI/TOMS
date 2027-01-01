"""make_ultimate_fx.py -- the effects of the bosses' ultimates (docs/gameplay/56_BOSS_ULTIMATES.md), assets/media/fx/ultimates.particle, made from
the table of ultimates.py. For each: <clip>_sign (its sign of light, lies on the ground), _mark (the same under the hero), _gather (round the boss), _way (what goes to
the hero, or falls on him) and _hit. 100 px are a metre. Run again after changing the table or an effect; particle_editor opens the file."""
import json
import os

from make_place_fx import ROOT, emitter, f_save, life
from ultimates import SKY_STRIKES, TABLE, WAY_STRIKES, clip

OUT = os.path.join(ROOT, 'assets', 'media', 'fx', 'ultimates.particle')
OUTWARD = life((0, 1, 1, 1, 1), (0.55, 1, 1, 1, 1), (1, 1, 1, 1, 0))
SWELL = life((0, 1, 1, 1, 0), (0.25, 1, 1, 1, 1), (0.7, 1, 1, 1, .9), (1, 1, 1, 1, 0))
OLD = ('dot', 'glow', 'ring', 'smoke', 'spark', 'square', 'star')   # of fx.atlas; the rest: ultimate.atlas
NORMAL = ('bee', 'page', 'leaf', 'coin', 'gear', 'mask', 'card', 'rock', 'petal', 'bat', 'square', 'thorn', 'skull')   # things, not light


def rgba(c, a=1.0, lift=0.0):
    return [round(min(1, v + (1 - v) * lift), 3) for v in c] + [round(a, 3)]


def make(name, sprite, count, lives, speed, size, low, high, at=0.0, rate=0, shape=None, way=-90, spread=180, over=OUTWARD, order=1, blend=None, grow=(1, .5), drag=0.0, gravity=0,
         spin=None, turn=(0, 360), align=False, radial=None, tangential=None, offset=None, outward=False, stop=None, repeat=None, alpha=1.0, lift=0.0):
    """One emitter: a burst of count at a time (or rate a second from then on)"""
    sprite = {'flame': 'flame_0'}.get(sprite, sprite)
    e = emitter(name, max(4, int(count)), rate, (10, 10), lives, speed, size, (rgba(low, alpha, lift), rgba(high, alpha, lift)), sprite, way, spread, over, blend or ('normal' if sprite in NORMAL else 'add'), order, grow=grow)
    if sprite not in OLD and not sprite.startswith('flame'):
        e['sprite'] = 'ultimate:' + sprite
    if sprite == 'flame_0':
        e['flipbook'] = {'frames': ['fx:flame_%d' % i for i in range(4)], 'mode': 'fps', 'fps': 14, 'randomStart': True}
    e['emission'] = {'rate': rate} if rate else {'rate': 0, 'bursts': [dict({'t': 0, 'count': count}, **(repeat or {}))]}
    e['shape'] = dict(shape or {'type': 'point'}, **({'outward': True} if outward else {}))
    forces = {k: v for k, v in (('drag', drag), ('gravity', [0, gravity] if gravity else None), ('radial', radial), ('tangential', tangential)) if v}
    if forces:
        e['forces'] = forces
    if at:
        e['start'] = at
    if stop:
        e['stop'] = stop
    if offset:
        e['offset'] = list(offset)
    if align:
        e['render']['alignToVelocity'] = True
    else:
        e['rotation'] = list(turn) if isinstance(turn, (tuple, list)) else turn
        if spin:
            e['spin'] = list(spin)
    return e


def ring(r, thick=0):
    return {'type': 'ring', 'radius': r, 'thickness': thick or r * .1}


def box(w, h):
    return {'type': 'box', 'size': [w, h]}


def sign(r):
    """3.6 m wide, turning slowly: it opens, burns brighter until the blow, and goes out"""
    low, high, s = r['low'], r['high'], 'sign_' + r['sign']
    still = r['sign'] in ('mask', 'crown', 'skull', 'bell', 'note', 'eye')
    open_up = life((0, 1, 1, 1, 0), (0.12, 1, 1, 1, .9), (0.8, 1, 1, 1, 1), (1, 1, 1, 1, 0))
    return [make('sign', s, 1, (2.6, 2.6), (0, 0), (390, 390), low, low, turn=0 if still else (0, 0), spin=None if still else (16, 16), over=open_up, order=2, grow=(.55, 1.06), lift=.25),
            make('halo', 'glow', 1, (2.5, 2.5), (0, 0), (560, 560), high, high, over=open_up, order=0, alpha=.45),
            make('ring', 'ring', 3, (1.1, 1.1), (0, 0), (420, 420), low, high, repeat={'repeat': 2, 'interval': .75, 'count': 1}, over=OUTWARD, order=1, grow=(.2, 1.15), alpha=.7),
            make('motes', r['flies'] if r['flies'] in ('star', 'dot') else 'glow', 40, (.7, 1.3), (10, 50), (10, 22), low, high, rate=26, stop=1.9, shape=ring(185), over=SWELL, order=3)]


def mark(r):   # the same sign under the hero, as it is about to strike; gone with the show
    out = sign(r)[:2]
    for e in out:
        e['life'] = [1.6, 1.6]
    return out


def gather(r):
    """Strength drawn in: streaks to its middle, what it throws going round it, a light that grows"""
    low, high, f = r['low'], r['high'], r['flies']
    thing = f in NORMAL
    return [make('in', 'spark', 70, (.45, .75), (-420, -260), (40, 90), low, high, rate=48, stop=1.7, shape=ring(260, 60), outward=True, over=SWELL, order=3, align=True, grow=(1, .3)),
            make('round', f, 34, (1.0, 1.7), (20, 60), (20, 38) if thing else (18, 40), low, high, rate=18, stop=1.8, shape=ring(150, 50), over=SWELL, order=4, tangential=420, radial=-160, spin=(-160, 160), lift=.2, grow=(.5, 1)),
            make('rise', f, 20, (.9, 1.5), (90, 220), (14, 30), high, low, rate=12, stop=1.9, shape=box(230, 20), offset=(0, 120), way=-90, spread=14, over=SWELL, order=2, spin=(-120, 120), lift=.1),
            make('heart', 'glow', 1, (2.2, 2.2), (0, 0), (330, 330), low, low, over=life((0, 1, 1, 1, 0), (.7, 1, 1, 1, .55), (.96, 1, 1, 1, .95), (1, 1, 1, 1, 0)), order=1, grow=(.25, 1.15), alpha=.8)]


def ready(r):   # the last moment before it goes: a flash, at the boss
    return [make('flash', 'rays', 1, (.34, .34), (0, 0), (420, 420), r['high'], r['high'], at=1.72, order=6, grow=(.3, 1.3), lift=.5), make('flash_ring', 'ring', 1, (.4, .4), (0, 0), (360, 360), r['low'], r['low'], at=1.76, order=5, grow=(.2, 1.8))]


# ---- what goes from it to him: each copy stands on the way, one after another

def way(r):
    low, high, k, f = r['low'], r['high'], r['strike'], r['flies']
    if k == 'thorns':
        return [make('thorns', 'thorn', 5, (.75, 1.0), (0, 0), (70, 140), low, high, shape=box(90, 20), turn=(-22, 22), over=life((0, 1, 1, 1, 0), (.1, 1, 1, 1, 1), (.75, 1, 1, 1, 1), (1, 1, 1, 1, 0)), order=2, grow=(.5, 1.1)),
                make('earth', 'rock', 7, (.4, .7), (140, 330), (10, 22), (.5, .4, .3), (.35, .28, .22), spread=50, gravity=900, spin=(-400, 400), order=1)]
    if k == 'wall':
        return [make('fire', 'flame', 26, (.5, .95), (60, 240), (60, 130), low, high, shape=box(110, 16), spread=12, over=SWELL, turn=0, order=2, grow=(1, .5)),
                make('heat', 'glow', 3, (.7, .9), (0, 30), (190, 260), low, high, order=1, alpha=.5), make('sparks', 'spark', 12, (.5, .9), (200, 420), (18, 40), high, low, spread=35, gravity=200, align=True, order=3)]
    if k == 'beam':
        return [make('core', 'glow', 2, (.42, .5), (0, 0), (150, 190), high, low, order=3, lift=.6, grow=(1, .4)), make('beam', 'column', 1, (.5, .5), (0, 0), (110, 110), low, low, turn=90, order=2, grow=(1, .7), lift=.2),
                make('sparks', 'spark', 12, (.25, .5), (160, 420), (22, 50), low, high, align=True, order=4)]
    many = k == 'swarm'
    flying = {'swarm': f, 'pages': 'page', 'gears': 'gear', 'skulls': 'skull', 'notes': f, 'cards': 'card', 'masks': 'mask', 'shards': 'shard', 'rings': f}[k]
    out = [make('things', flying, 11 if many else 6, (.5, .8), (60, 230), (24, 44) if many else (34, 66), low, high, shape={'type': 'circle', 'radius': 46}, drag=1.5, spin=(-340, 340), order=3, lift=.15, grow=(.7, 1)),
           make('trail', 'glow', 2, (.3, .45), (0, 20), (110, 160), low, high, order=1, alpha=.6), make('streaks', 'spark', 8, (.25, .45), (120, 320), (24, 52), low, high, align=True, order=2)]
    if k == 'rings':
        out.append(make('wave', 'ring', 1, (.5, .5), (0, 0), (210, 210), high, high, order=4, grow=(.3, 1.5)))
    return out


# ---- what falls on him from above: made over his feet, landing at 0.55 s

def sky(r):
    low, high, k = r['low'], r['high'], r['strike']
    if k == 'bolts':
        return [make('first', 'bolt', 2, (.16, .24), (0, 0), (90, 120), high, low, at=.22, shape=box(190, 1), offset=(0, -230), turn=0, over=OUTWARD, order=4, grow=(1, 1), lift=.4),
                make('clouds', 'smoke', 9, (.9, 1.3), (10, 40), (170, 260), low, high, shape=box(330, 30), offset=(0, -470), over=SWELL, order=1, alpha=.45, spin=(-30, 30)),
                make('glimmer', 'rays', 4, (.2, .3), (0, 0), (70, 120), high, low, at=.1, shape=box(280, 40), offset=(0, -440), order=2, repeat={'repeat': 2, 'interval': .15, 'count': 2}, lift=.4)]
    thing = {'stars': 'star', 'rocks': 'rock', 'coins': 'coin'}[k]
    size = {'stars': (40, 80), 'rocks': (46, 110), 'coins': (22, 40)}[k]
    out = [make('fall', thing, {'stars': 14, 'rocks': 11, 'coins': 46}[k], (.48, .6), (820, 1020), size, low, high, shape=box(330, 180), offset=(0, -480), way=90, spread=4, over=SWELL, order=4, spin=(-260, 260), grow=(1, 1), lift=.1)]
    if k != 'rocks':
        out.append(make('tails', 'spark', 16, (.45, .58), (820, 1000), (130, 230), low, high, shape=box(330, 200), offset=(0, -520), way=90, spread=4, over=SWELL, order=3, align=True, grow=(1, 1)))
    else:
        out.append(make('dust', 'smoke', 8, (.6, .9), (200, 420), (90, 150), (.5, .45, .4), (.4, .36, .33), shape=box(330, 60), offset=(0, -460), way=90, spread=12, over=SWELL, order=2, blend='normal', alpha=.5))
    return out


# ---- it strikes: at his middle (70 px over the ground)

def shock(r, big=1.0):
    low, high = r['low'], r['high']
    return [make('light', 'rays', 1, (.42, .42), (0, 0), (400 * big, 400 * big), high, high, order=8, grow=(.35, 1.25), lift=.4, alpha=.8), make('flash', 'glow', 1, (.5, .5), (0, 0), (430 * big, 430 * big), low, low, order=7, grow=(.5, 1.1), alpha=.6),
            make('wave', 'ring', 2, (.55, .7), (0, 0), (330 * big, 330 * big), low, high, order=5, grow=(.15, 1.9)),
            make('sparks', 'spark', 34, (.35, .8), (320, 900), (30, 80), low, high, gravity=500, drag=1.3, align=True, order=6, lift=.15),
            make('smoke', 'smoke', 7, (.7, 1.2), (40, 160), (130, 210), low, high, order=0, alpha=.28, grow=(.6, 1.6), spin=(-40, 40))]


def hit(r):
    low, high, k, f = r['low'], r['high'], r['strike'], r['flies']
    bits = make('bits', f, 20, (.7, 1.2), (160, 520), (20, 42), low, high, gravity=420, drag=1.2, spin=(-360, 360), order=4, lift=.1)
    own = {
        'pillar': lambda: [make('pillar', 'column', 3, (.75, .95), (0, 0), (210, 300), low, high, shape=box(60, 1), offset=(0, -330), turn=0, order=3, grow=(.5, 1), over=SWELL, lift=.25),
                           make('up', 'flame' if f == 'flame' else f, 30, (.5, .95), (420, 900), (30, 70), low, high, shape=box(150, 10), offset=(0, 60), spread=10, turn=0 if f == 'flame' else (0, 360), order=4)],
        'vortex': lambda: [make('whirl', f, 44, (.8, 1.1), (30, 90), (26, 56), low, high, shape=ring(190, 90), tangential=1500, radial=-650, over=SWELL, order=4, spin=(200, 500)),
                           make('arms', 'slash', 7, (.5, .8), (0, 0), (260, 420), low, high, shape={'type': 'circle', 'radius': 50}, spin=(420, 640), order=3, grow=(1.2, .3), over=SWELL)],
        'swarm': lambda: [make('all', f, 40, (.7, 1.1), (90, 420), (24, 50), low, high, shape=ring(150, 80), tangential=900, radial=-500, order=5, spin=(-200, 200), lift=.1)],
        'cloud': lambda: [make('cloud', 'smoke', 20, (1.0, 1.6), (70, 260), (150, 260), low, high, drag=1.6, order=3, alpha=.6, grow=(.5, 1.5), spin=(-50, 50)), make('spores', f, 30, (.9, 1.5), (60, 300), (18, 36), low, high, drag=1.2, order=5, gravity=-60)],
        'shards': lambda: [make('shards', 'shard', 26, (.5, .9), (380, 900), (30, 78), low, high, gravity=700, drag=1.1, order=5, spin=(-500, 500), lift=.3), make('crystal', 'shard', 9, (.8, 1.0), (0, 0), (120, 210), high, low, shape=box(190, 10), offset=(0, 40), turn=(-35, 35), over=SWELL, order=3, grow=(.4, 1.05))],
        'pages': lambda: [make('pages', 'page', 22, (.9, 1.4), (120, 480), (30, 60), (1, .96, .85), high, drag=1.4, gravity=130, spin=(-300, 300), order=5), make('word', 'sign_' + r['sign'], 1, (.7, .7), (0, 0), (260, 260), low, low, turn=0, order=4, grow=(.4, 1.4))],
        'beam': lambda: [make('down', 'column', 2, (.7, .8), (0, 0), (260, 300), high, low, offset=(0, -330), turn=0, order=4, over=SWELL, grow=(1, .6), lift=.35), make('feathers', f, 20, (.9, 1.5), (80, 330), (24, 46), low, high, drag=1, gravity=120, spin=(-180, 180), order=5)],
        'skulls': lambda: [make('skulls', 'skull', 9, (.7, 1.1), (100, 300), (60, 110), low, high, drag=1, gravity=-160, turn=(-20, 20), order=5, blend='add', grow=(.5, 1.2), lift=.15), make('souls', 'glow', 14, (.7, 1.1), (80, 260), (50, 90), low, high, gravity=-280, order=3, alpha=.7)],
        'stars': lambda: [make('stars', 'star', 30, (.6, 1.1), (200, 680), (30, 80), low, high, drag=1.3, gravity=260, spin=(-200, 200), order=5, lift=.3), make('pillar', 'column', 2, (.5, .6), (0, 0), (180, 220), high, low, offset=(0, -330), turn=0, order=3, grow=(1, .4))],
        'clock': lambda: [make('face', 'sign_clock', 1, (.8, .8), (0, 0), (330, 330), low, low, turn=0, order=5, grow=(1.3, .7), lift=.3, over=SWELL), make('hands', 'slash', 2, (.45, .5), (0, 0), (440, 440), high, high, order=6, grow=(.4, 1.2), lift=.5), make('gears', 'gear', 12, (.7, 1.1), (200, 520), (30, 64), low, high, gravity=600, spin=(-400, 400), order=4)],
        'cuts': lambda: [make('cuts', 'slash', 3, (.26, .34), (0, 0), (380, 560), high, low, order=7, repeat={'repeat': 2, 'interval': .08, 'count': 2}, grow=(.5, 1.15), lift=.55, shape={'type': 'circle', 'radius': 30}),
                         make('after', 'slash', 5, (.5, .7), (0, 0), (300, 460), low, low, order=4, grow=(1, 1.3), alpha=.55, shape={'type': 'circle', 'radius': 45})],
        'splash': lambda: [make('splash', 'dot', 46, (.5, .95), (260, 760), (18, 52), low, high, spread=75, gravity=1200, order=5, blend='normal', alpha=.9), make('crown', 'dot', 24, (.6, .8), (360, 520), (26, 44), high, low, shape=box(190, 6), offset=(0, 60), spread=24, gravity=1100, order=4)],
        'notes': lambda: [make('notes', 'note', 20, (.9, 1.4), (120, 420), (30, 62), low, high, drag=1, gravity=-120, turn=(-25, 25), order=5, lift=.2, blend='add'), make('waves', 'ring', 4, (.7, .7), (0, 0), (260, 260), high, low, repeat={'repeat': 3, 'interval': .11, 'count': 1}, order=4, grow=(.2, 1.9))],
        'rings': lambda: [make('waves', 'ring', 5, (.7, .8), (0, 0), (340, 340), low, high, repeat={'repeat': 4, 'interval': .1, 'count': 1}, order=6, grow=(.15, 1.9)), make('bell', 'sign_' + r['sign'], 1, (.7, .7), (0, 0), (280, 280), low, low, turn=0, order=5, grow=(.6, 1.3))],
        'cards': lambda: [make('cards', 'card', 24, (.8, 1.3), (200, 620), (30, 56), (1, .95, .85), low, drag=1.4, gravity=280, spin=(-500, 500), order=5)],
        'bite': lambda: [make('upper', 'fangs', 1, (.5, .5), (330, 330), (330, 330), (1, .97, .88), (1, .97, .88), offset=(0, -130), way=90, spread=0, turn=0, order=8, drag=5, grow=(1, 1)),
                         make('lower', 'fangs', 1, (.5, .5), (330, 330), (330, 330), (1, .97, .88), (1, .97, .88), offset=(0, 130), way=-90, spread=0, turn=180, order=8, drag=5, grow=(1, 1))],
        'gears': lambda: [make('gears', 'gear', 9, (.8, 1.2), (160, 460), (70, 150), low, high, gravity=500, spin=(-420, 420), order=5, grow=(1, .8)), make('grind', 'spark', 40, (.3, .6), (500, 1100), (40, 90), FIRE_HOT, low, align=True, gravity=800, order=6)],
        'rocks': lambda: [make('rocks', 'rock', 18, (.7, 1.1), (260, 720), (30, 90), (.62, .56, .5), (.4, .36, .33), spread=80, gravity=1200, spin=(-360, 360), order=5), make('crack', 'crack', 1, (1.0, 1.0), (0, 0), (420, 420), low, high, offset=(0, 60), order=3, grow=(.5, 1.05)), make('dust', 'smoke', 12, (.8, 1.3), (160, 380), (120, 200), (.6, .55, .5), (.45, .42, .4), spread=88, drag=2, order=2, blend='normal', alpha=.6, grow=(.6, 1.6))],
        'bolts': lambda: [make('bolt', 'bolt', 3, (.24, .36), (0, 0), (120, 170), high, low, shape=box(50, 1), offset=(0, -215), turn=0, order=7, grow=(1, 1), lift=.5, repeat={'repeat': 2, 'interval': .1, 'count': 1}), make('arcs', 'bolt', 7, (.2, .35), (0, 0), (50, 80), low, high, shape={'type': 'circle', 'radius': 90}, order=6, lift=.3)],
        'thorns': lambda: [make('thorns', 'thorn', 13, (.8, 1.05), (0, 0), (110, 240), low, high, shape=box(240, 14), offset=(0, 10), turn=(-38, 38), over=life((0, 1, 1, 1, 0), (.08, 1, 1, 1, 1), (.8, 1, 1, 1, 1), (1, 1, 1, 1, 0)), order=4, grow=(.5, 1.1)), make('petals', f, 22, (.9, 1.4), (120, 420), (18, 36), low, high, drag=1.2, gravity=220, spin=(-280, 280), order=5)],
        'masks': lambda: [make('masks', 'mask', 7, (.7, 1.0), (40, 160), (90, 170), (1, .97, .92), low, shape=ring(130, 40), turn=(-18, 18), order=5, over=SWELL, grow=(.6, 1.25)), make('laugh', 'rays', 3, (.4, .5), (0, 0), (150, 240), low, high, shape={'type': 'circle', 'radius': 90}, order=4)],
        'coins': lambda: [make('coins', 'coin', 48, (.7, 1.2), (260, 820), (18, 40), (1, .86, .35), (1, .72, .2), spread=80, gravity=1200, spin=(-400, 400), order=5), make('gleam', 'star', 14, (.4, .8), (80, 320), (30, 64), high, low, order=6, lift=.4)],
        'elements': lambda: [make('fire', 'flame', 20, (.5, .9), (220, 560), (46, 100), (1, .5, .12), (1, .3, .08), order=5, turn=0), make('ice', 'shard', 16, (.5, .9), (300, 760), (30, 70), (.6, .92, 1), (.85, 1, 1), order=6, spin=(-400, 400), gravity=500),
                             make('thunder', 'bolt', 5, (.2, .34), (0, 0), (80, 130), (1, .95, .5), (.7, .8, 1), shape=box(170, 20), offset=(0, -170), order=7, turn=(-12, 12), lift=.3), make('poison', 'smoke', 9, (.8, 1.3), (80, 240), (130, 210), (.6, .3, 1), (.4, 1, .4), order=3, alpha=.5)],
        'collapse': lambda: [make('in', 'spark', 60, (.35, .55), (-900, -500), (60, 140), low, high, shape=ring(320, 60), outward=True, over=SWELL, align=True, order=5, lift=.2), make('hole', 'dot', 1, (.75, .75), (0, 0), (330, 330), (.02, .0, .05), (.02, .0, .05), blend='normal', order=6, grow=(1.1, .1)),
                             make('rim', 'ring', 2, (.75, .75), (0, 0), (360, 360), low, high, order=7, grow=(1.15, .12), lift=.3), make('out', 'rays', 1, (.5, .5), (0, 0), (620, 620), high, low, at=.55, order=8, grow=(.2, 1.2), lift=.4)],
        'wall': lambda: [make('wall', 'flame', 54, (.6, 1.1), (160, 520), (70, 160), low, high, shape=box(360, 16), offset=(0, 60), spread=9, turn=0, order=5, over=SWELL, grow=(1, .5)), make('heat', 'glow', 5, (.7, 1), (0, 40), (260, 360), low, high, shape=box(260, 30), order=2, alpha=.55)],
    }[k]()
    return shock(r, .8 if k in ('collapse', 'cuts') else 1.0) + own + ([bits] if k not in ('coins', 'rocks', 'swarm', 'cloud', 'elements') else [])


FIRE_HOT = (1, .8, .35)


def main():
    effects = []
    for r in TABLE:
        name = clip(r)
        parts = {'_sign': (sign(r), 2.6), '_mark': (mark(r), 1.6), '_gather': (gather(r) + ready(r), 2.4), '_hit': (hit(r), 1.6)}
        if r['strike'] in WAY_STRIKES:
            parts['_way'] = (way(r), 1.0)
        elif r['strike'] in SKY_STRIKES:
            parts['_way'] = (sky(r), 1.2)
        effects += [{'name': name + tail, 'duration': long, 'emitters': e} for tail, (e, long) in parts.items()]
    for e in effects:
        for m in e['emitters']:   # (numbers as short as they can be)
            m['color'] = [[round(v, 2) for v in c] for c in m['color']]
    f_save(OUT, {'version': 1, 'atlases': ['../atlas/fx.atlas', '../atlas/ultimate.atlas'], 'effects': effects})
    print('ultimates.particle: %d effects, %d emitters, %d KB' % (len(effects), sum(len(e['emitters']) for e in effects), os.path.getsize(OUT) // 1024))


if __name__ == '__main__':
    main()
