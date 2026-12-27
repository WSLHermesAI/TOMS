#!/usr/bin/env python3
"""lighten.py -- cuts a 3D model down so the game can draw it on a phone (docs/engine/28_AI_3D_MODELS.md section 4).

    python tools/model3d/lighten.py house.glb --kind building --triangles 6000
    python tools/model3d/lighten.py toad.glb --kind creature --triangles 3000

Writes <name>_<triangles>.glb beside the model, which stays as it is.
  building: drops the walls hidden inside, then merges triangles. Keeps thin walls, signs and sharp edges.
  creature: puts one closed skin round the model and bakes the colour and the small shapes into its textures. It can bend.
Runs Blender without a window, on the processor only. Set TOMS_BLENDER to its blender.exe if it is not in Program Files.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

KINDS = {'building': 6000, 'creature': 3000}   # and the triangles each still looks good with (docs/engine/28)


def blender():
    found = sorted(Path(os.environ.get('ProgramFiles', 'C:/Program Files')).glob('Blender Foundation/Blender */blender.exe'))
    path = os.environ.get('TOMS_BLENDER') or (str(found[-1]) if found else '')
    if not path or not Path(path).is_file():
        sys.exit('Blender was not found: install it from https://www.blender.org/download/ or set TOMS_BLENDER to its blender.exe')
    return path


def lighten(model, kind, triangles=None, texture=1024, detail=220, face=None, thin=False):
    """Makes the light copy beside the model and returns its path."""
    model = Path(model).resolve()
    if not model.is_file():
        sys.exit('no model: %s' % model)
    triangles = triangles or KINDS[kind]
    target = model.with_name('%s_%d.glb' % (model.stem, triangles))
    target.unlink(missing_ok=True)
    done = subprocess.run([blender(), '-b', '--factory-startup', '-P', str(Path(__file__).with_name('lighten_blender.py')), '--',
                           str(model), str(target), kind, str(triangles), str(texture), str(detail), '1' if thin else '0', *(face or [])],
                          capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=900)
    if not target.is_file():
        sys.exit('Blender could not do it:\n' + (done.stdout + done.stderr)[-2000:])
    count = next((int(l.split()[-1]) for l in done.stdout.splitlines() if l.startswith('LIGHTEN triangles')), 0)
    print('%s: %d triangles, %.1f MB' % (target, count, target.stat().st_size / 1e6), flush=True)
    if count > triangles * 1.1:
        print('  asked for %d: its loose pieces cannot be merged further; look at it, or try the other --kind' % triangles, flush=True)
    return target


def main():
    ap = argparse.ArgumentParser(description='Cuts a 3D model down for phones (docs/engine/28_AI_3D_MODELS.md).')
    ap.add_argument('model')
    ap.add_argument('--kind', choices=tuple(KINDS), required=True)
    ap.add_argument('--triangles', type=int, help='default: %s' % ', '.join('%s %d' % k for k in KINDS.items()))
    ap.add_argument('--texture', type=int, default=1024, help='the textures\' size')
    ap.add_argument('--detail', type=int, default=220, help='creature: how fine the new skin is; 420 keeps thin cloth whole, 800 a skirt or a long coat')
    ap.add_argument('--face', nargs=4, metavar=('PICTURE', 'X', 'Z', 'SIZE'), help='creature: a front view to paint over the face: the picture, its middle and its width in the model')
    ap.add_argument('--thin', action='store_true', help='creature: gives cloth that is a single sheet a thickness first (a skirt that vanishes)')
    args = ap.parse_args()
    lighten(args.model, args.kind, args.triangles, args.texture, args.detail, args.face, args.thin)


if __name__ == '__main__':
    main()
