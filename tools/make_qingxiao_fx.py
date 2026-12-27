#!/usr/bin/env python3
"""make_qingxiao_fx.py -- the magic knife Qingxiao's particle effects in assets/media/fx/battle.particle (docs/gameplay/47).

    qingxiao_release_1..3   off the blade as it swings, by the weapon's level
    qingxiao_hit_1..3       the cut on the monster, by the weapon's level; _great, _perfect: by the bar's result
    qingxiao_slash          the cut itself (the game turns it another way for each point of the bar)
    qingxiao_star_trail, _corner, _step   the six-pointed star shown, its points, and a point the player lit
    qingxiao_star_cast      round the hero in the introduction
    qingxiao_star_mark      a small star cut into the monster at each hit of the ultimate; _star_finale: the last, big one
Built from the fx atlas's own sprites, with make_magic_fx.py's helpers. Replaces its effects by name; the others stay as they are.
Run: python tools/make_qingxiao_fx.py
"""
import json
import math
import os

from make_magic_fx import FADE, OUT, ROOT, burst, one, spray

WHITE, JADE, SKY, VIOLET = [0.9, 1, 0.97, 1], [0.2, 0.95, 0.7, 1], [0.35, 0.8, 1, 1], [0.6, 0.5, 1, 1]


def streak(name, colors, length, angle, count, size, life, t=0.0, order=2, offset=None):
    """Long sparks along a line, turned along it: a cut."""
    e = {'name': name, 'maxParticles': count, 'emission': burst(count, t), 'shape': {'type': 'line', 'length': length, 'angle': angle},
         'life': life, 'speed': [5, 10], 'direction': angle, 'spread': 2, 'size': size, 'color': colors, 'sprite': 'fx:spark',
         'overLife': {'color': FADE, 'size': [{'t': 0, 'v': 0.4, 'ease': 'backOut'}, {'t': 0.3, 'v': 1.4, 'ease': 'quadraticIn'}, {'t': 1, 'v': 0.3}]},
         'render': {'blend': 'add', 'alignToVelocity': True, 'order': order}}
    if offset:
        e['offset'] = [round(v, 1) for v in offset]
    return e


def star(radius, count, size, life, t=0.0, gap=0.05):
    """A six-pointed star of light: the six sides of two triangles, one after another."""
    out = []
    for tri, turn in enumerate((-90, 90)):
        pts = [(radius * math.cos(math.radians(turn + 120 * k)), radius * math.sin(math.radians(turn + 120 * k))) for k in range(3)]
        for k in range(3):
            (ax, ay), (bx, by) = pts[k], pts[(k + 1) % 3]
            n = tri * 3 + k
            out.append(streak(f'side_{n + 1}', [WHITE, JADE if tri == 0 else SKY], round(math.hypot(bx - ax, by - ay), 1),
                              round(math.degrees(math.atan2(by - ay, bx - ax)), 1), count, size, life, t=round(t + n * gap, 3),
                              order=3, offset=[(ax + bx) / 2, (ay + by) / 2]))
    return out


def release(k):
    e = [spray('sparks', 'fx:spark', [WHITE, JADE], [4 + 4 * k, 6 + 5 * k], [70 + 30 * k, 150 + 50 * k], [10, 14 + 2 * k], [0.2, 0.42], gravity=60)]
    if k >= 2:
        e.append(one('glow', 'fx:glow', JADE[:3] + [0.7], 70 + 25 * k, (0.6, 1.6), 0.3, order=-1))
    if k >= 3:
        e.append(spray('stars', 'fx:star', [WHITE, SKY], [5, 7], [80, 170], [12, 20], [0.4, 0.7], gravity=80, align=False, spin=True))
        e.append(one('ring', 'fx:ring', SKY, 32, (1, 3), 0.35))
    return {'name': f'qingxiao_release_{k}', 'duration': 0.8, 'emitters': e}


def hit(name, k):
    """k 1..5: the level's three, then great and perfect."""
    size = [18 + 5 * k, 30 + 7 * k]
    e = [streak('cut', [WHITE, JADE], 110 + 28 * k, -38, 8 + 2 * k, size, [0.2, 0.3], order=3),
         one('flash', 'fx:star', WHITE, 52 + 18 * k, (0.6, 1.4), 0.17, order=4, rotation=[0, 45]),
         spray('sparks', 'fx:spark', [WHITE, JADE], [8 + 4 * k, 11 + 5 * k], [170 + 30 * k, 320 + 50 * k], [11, 17 + 2 * k], [0.22, 0.45], gravity=160)]
    if k >= 2:
        e.append(streak('back_cut', [SKY, WHITE], 95 + 26 * k, 36, 7 + 2 * k, size, [0.2, 0.3], t=0.06))
    if k >= 3:
        e += [one('ring', 'fx:ring', JADE, 38 + 4 * k, (1, 3.2), 0.4), one('glow', 'fx:glow', SKY[:3] + [0.6], 130 + 20 * k, (0.5, 1.4), 0.3, order=-1)]
    if k >= 4:
        e.append(spray('stars', 'fx:star', [WHITE, SKY], [3 * k, 4 * k], [150, 330], [15, 26], [0.45, 0.85], gravity=220, align=False, spin=True))
    if k >= 5:
        e += star(105, 7, [22, 32], [0.3, 0.42], t=0.08, gap=0.03) + [one('shock', 'fx:ring', WHITE, 54, (1, 5), 0.55, t=0.26)]
    return {'name': name, 'duration': 1.2, 'emitters': e}


def all_effects():
    out = [release(k) for k in (1, 2, 3)] + [hit(f'qingxiao_hit_{k}', k) for k in (1, 2, 3)]
    out += [hit('qingxiao_great', 4), hit('qingxiao_perfect', 5)]
    out.append({'name': 'qingxiao_slash', 'duration': 0.7, 'emitters': [
        streak('slash', [WHITE, JADE], 360, 0, 16, [60, 84], [0.18, 0.25], order=4),
        streak('after_1', [JADE[:3] + [0.7], SKY], 330, 0, 13, [54, 76], [0.22, 0.28], t=0.04, order=3),
        streak('after_2', [SKY[:3] + [0.45], VIOLET[:3] + [0.4]], 300, 0, 11, [48, 70], [0.24, 0.32], t=0.08, order=2)]})
    out.append({'name': 'qingxiao_star_trail', 'duration': 0.8, 'emitters': [
        one('halo', 'fx:glow', JADE[:3] + [0.55], 70, (0.5, 1.4), 0.5),
        one('glint', 'fx:star', WHITE, 34, (0.6, 1.5), 0.35, order=2, rotation=[0, 45]),
        spray('motes', 'fx:spark', [JADE, SKY], [4, 6], [25, 75], [9, 15], [0.3, 0.6], gravity=-40)]})
    out.append({'name': 'qingxiao_star_corner', 'duration': 1.0, 'emitters': [
        one('flash', 'fx:star', WHITE, 96, (0.6, 1.6), 0.28, order=2, rotation=[0, 45]),
        one('ring', 'fx:ring', JADE, 42, (1, 3), 0.42),
        spray('sparks', 'fx:spark', [WHITE, JADE], [14, 20], [140, 290], [12, 20], [0.3, 0.6], gravity=80)]})
    out.append({'name': 'qingxiao_star_step', 'duration': 1.1, 'emitters': [
        one('flash', 'fx:glow', WHITE, 170, (0.5, 1.5), 0.28, order=2),
        one('ring', 'fx:ring', JADE, 52, (1, 4), 0.48),
        one('ring_2', 'fx:ring', SKY, 40, (1, 3.4), 0.45, t=0.08),
        spray('stars', 'fx:star', [WHITE, JADE], [14, 20], [170, 340], [16, 28], [0.45, 0.85], gravity=160, align=False, spin=True)]})
    out.append({'name': 'qingxiao_star_cast', 'duration': 1.4, 'emitters': [
        one('glow', 'fx:glow', JADE[:3] + [0.55], 300, (0.4, 1.3), 0.8, order=-1),
        one('ring', 'fx:ring', SKY, 60, (1, 5), 0.7),
        spray('rise', 'fx:spark', [WHITE, JADE], [26, 34], [120, 330], [13, 22], [0.5, 0.95], gravity=-160, direction=-90, spread=110, drag=1.5),
        *star(135, 9, [26, 36], [0.45, 0.6], gap=0.07)]})
    out.append({'name': 'qingxiao_star_mark', 'duration': 1.0, 'emitters': [
        one('flash', 'fx:star', WHITE, 110, (0.6, 1.5), 0.2, order=4, rotation=[0, 45]),
        spray('sparks', 'fx:spark', [WHITE, JADE], [14, 20], [200, 420], [14, 24], [0.25, 0.5], gravity=140),
        *star(80, 6, [20, 30], [0.25, 0.36], gap=0.015)]})
    out.append({'name': 'qingxiao_star_finale', 'duration': 1.8, 'emitters': [
        *star(200, 14, [44, 64], [0.55, 0.75], gap=0.04),
        one('flash', 'fx:glow', WHITE, 480, (0.3, 1.4), 0.45, order=2, t=0.26),
        one('ring', 'fx:ring', JADE, 72, (1, 6), 0.7, t=0.26),
        one('ring_2', 'fx:ring', SKY, 60, (1, 7.5), 0.8, t=0.36),
        spray('burst', 'fx:spark', [WHITE, JADE], [46, 62], [320, 760], [24, 44], [0.4, 0.8], gravity=120, t=0.26),
        spray('stars', 'fx:star', [WHITE, SKY], [22, 30], [200, 470], [18, 34], [0.7, 1.2], gravity=180, align=False, spin=True, t=0.3)]})
    return out


def main():
    with open(OUT, encoding='utf-8') as f:
        data = json.load(f)
    made = all_effects()
    names = {e['name'] for e in made}
    data['effects'] = [e for e in data['effects'] if e['name'] not in names] + made
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write(json.dumps(data, indent=1, ensure_ascii=False) + '\n')
    print(f'{os.path.relpath(OUT, ROOT)}: {len(made)} qingxiao effects made')


if __name__ == '__main__':
    main()
