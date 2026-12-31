#!/usr/bin/env python3
"""make_prop.py -- a story scene's thing from its picture (docs/gameplay/48_CINEMATIC_STORY.md section 9).

    python tools/model3d/make_prop.py barrel star ...  [--only-place]

Build/art_out/props/<name>_1.png -> the full model and its light copy (make_model.py) -> assets/media/actors3d/prop_<name>.glb: 1 tall,
its foot at the origin, as the scene's "height" expects. --only-place: the last step alone, from the light copy there is.
"""
import argparse
import json
import struct
import subprocess
import sys

from make_model import OUT as MODELS, ROOT

TO = ROOT / 'assets' / 'media' / 'actors3d'
PICTURES = ROOT / 'Build' / 'art_out' / 'props'
TRIANGLES = {'feast': 9000, 'oak': 9000, 'sheep': 5000, 'bucket': 1500, 'barrel': 3000}
CREATURE = ('sheep',)


def place(source, target):
    """One node above the model that makes it 1 tall, with its foot at the origin."""
    raw = source.read_bytes()
    n = struct.unpack('<I', raw[12:16])[0]
    doc, rest = json.loads(raw[20:20 + n]), raw[20 + n:]
    low, high = [1e9] * 3, [-1e9] * 3
    for node in doc['nodes']:   # (a light copy has its points where they are: no turned nodes)
        if any(k in node for k in ('rotation', 'matrix')):
            raise SystemExit('%s: a turned node' % source.name)
        t, s = node.get('translation', [0, 0, 0]), node.get('scale', [1, 1, 1])
        for p in doc['meshes'][node['mesh']]['primitives'] if 'mesh' in node else []:
            a = doc['accessors'][p['attributes']['POSITION']]
            for k in range(3):
                low[k] = min(low[k], a['min'][k] * s[k] + t[k])
                high[k] = max(high[k], a['max'][k] * s[k] + t[k])
    size = 1 / (high[1] - low[1])
    scene = doc['scenes'][doc.get('scene', 0)]
    doc['nodes'].append({'name': target.stem, 'children': scene['nodes'], 'scale': [size] * 3,
                         'translation': [-(low[0] + high[0]) / 2 * size, -low[1] * size, -(low[2] + high[2]) / 2 * size]})
    scene['nodes'] = [len(doc['nodes']) - 1]
    text = json.dumps(doc, separators=(',', ':')).encode()
    text += b' ' * (-len(text) % 4)
    target.write_bytes(struct.pack('<III', 0x46546C67, 2, 20 + len(text) + len(rest)) + struct.pack('<II', len(text), 0x4E4F534A) + text + rest)
    print('%s: %.2f wide, %.2f deep for 1 tall, %.1f MB' % (target.name, (high[0] - low[0]) * size, (high[2] - low[2]) * size, target.stat().st_size / 1e6), flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='+')
    p.add_argument('--only-place', action='store_true')
    a = p.parse_args()
    for name in a.names:
        n = TRIANGLES.get(name, 6000)
        if not a.only_place:
            subprocess.run([sys.executable, str(ROOT / 'tools' / 'model3d' / 'make_model.py'), str(PICTURES / (name + '_1.png')), '--name', 'prop_' + name,
                            '--kind', 'creature' if name in CREATURE else 'building', '--triangles', str(n), '--texture', '512'], check=True)
        place(MODELS / ('prop_%s_%d.glb' % (name, n)), TO / ('prop_%s.glb' % name))


if __name__ == '__main__':
    main()
