#!/usr/bin/env python3
"""list_monsters.py -- puts the finished monster models in the game: their lines in assets/data/actors3d.json (docs/engine/31_LOW_POLY_MONSTERS.md §5).

    python tools/model3d/list_monsters.py [--check]

Every assets/media/actors3d/mon_<name>.glb gets its figure (as tall as the monster's 2D picture was) and its line in "monsters", and so do the
monsters that wear another one's model (monster_designs.py SAME). What is already there keeps its other settings; only the scale is
measured anew. --check changes nothing and says which monsters are still 2D.
"""
import json
import re
import struct
import sys
from pathlib import Path

from monster_designs import SAME

ROOT = Path(__file__).resolve().parents[2]
BOOK = ROOT / 'assets/data/actors3d.json'
MODELS = ROOT / 'assets/media/actors3d'
TALL = 0.88   # of its picture's height: the pictures had some empty room above


def height(path):
    data = path.read_bytes()
    head = json.loads(data[20:20 + struct.unpack('<I', data[12:16])[0]])
    return max(head['accessors'][p['attributes']['POSITION']]['max'][1] for m in head['meshes'] for p in m['primitives'])


def main():
    enemies = json.loads((ROOT / 'assets/data/enemies.json').read_text(encoding='utf-8'))
    with BOOK.open(encoding='utf-8', newline='') as f:
        text = f.read()
    end = '\r\n' if '\r\n' in text else '\n'
    book = json.loads(text)
    figures, monsters = [], []
    for path in sorted(MODELS.glob('mon_*.glb')):
        name, scale = path.stem, '%.3f' % (TALL / height(path))
        if name in book['actors']:
            text = re.sub(r'("%s": \{[^{}]*?"scale": )[\d.]+' % name, lambda m: m.group(1) + scale, text, count=1)
        else:
            figures.append('  "%s": {"base": "boss", "model": "actors3d/%s", "smooth": 2, "scale": %s},' % (name, path.name, scale))
    have = {p.stem[4:] for p in MODELS.glob('mon_*.glb')}
    for name in [*sorted(have), *(n for n, other in SAME.items() if other in have)]:
        assert name in enemies, name
        if name not in book['monsters']:
            monsters.append('"%s": "mon_%s"' % (name, SAME.get(name, name)))
    if '--check' in sys.argv:
        flat = [n for n in enemies if n not in book['monsters']]
        print('%d of %d monsters are 2D: %s' % (len(flat), len(enemies), ' '.join(flat)))
        return
    if figures:
        text = text.replace('  "mon_capling": {', end.join(figures) + end + '  "mon_capling": {', 1)
    if monsters:
        at = '  "gearjaw": "boss_gearjaw"'
        lines = [', '.join(monsters[i:i + 4]) + ',' for i in range(0, len(monsters), 4)]
        text = text.replace(at, ''.join('  ' + l + end for l in lines) + at, 1)
    json.loads(text)
    with BOOK.open('w', encoding='utf-8', newline='') as f:
        f.write(text)
    print('%d figures and %d monsters added' % (len(figures), len(monsters)))


if __name__ == '__main__':
    main()
