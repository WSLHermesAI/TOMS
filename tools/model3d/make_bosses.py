#!/usr/bin/env python3
"""make_bosses.py -- the bosses' 3D models from their painted pictures, up to the skeleton (docs/engine/29_3D_HERO.md section 10).

    python tools/model3d/make_bosses.py [gearjaw] [vorkath] ... [--again]        (all of them, weapons too, without a name)

For each: the picture (paint_bosses.py) -> <name>.glb by TRELLIS.2 -> a lighter one -> UniRig's skeleton. The graphics card makes one
model at a time; the processor lightens the finished ones meanwhile. What is already there is kept, unless --again.
Writes Build/art_out/models/boss_<name>.glb, boss_<name>_<triangles>.glb and boss_<name>_rigged.glb. The next step is
make_actors_3d.py <name>. UniRig: D:/Work/AI/UniRig, or set TOMS_UNIRIG to its folder.
"""
import argparse
import json
import os
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from lighten import lighten
from make_model import OUT, Workflow, answering, ask, run, start_server, upload
from paint_bosses import BOSSES, THINGS
from paint_bosses import OUT as PICTURES

UNIRIG = Path(os.environ.get('TOMS_UNIRIG', 'D:/Work/AI/UniRig'))
CHOSEN = {'vorkath': 3, 'chronoknight_shield': 2, 'fungolem': 2}       # the picture taken, when it is not the first one
TRIANGLES = 14000             # a boss stands near the camera and stays detailed (the owner, 2026-12-23)
THING_TRIANGLES = 1500


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='*', metavar='name', help=', '.join([*BOSSES, *THINGS]))
    p.add_argument('--again', action='store_true', help='make them anew')
    p.add_argument('--seed', type=int, default=42, help='another number: another try')
    a = p.parse_args()
    names = a.names or [*BOSSES, *THINGS]
    if not answering():
        start_server()
    workflow = Workflow(json.loads(ask('/object_info')))

    def light(name):
        many, texture, detail = (THING_TRIANGLES, 1024, 220) if name in THINGS else (TRIANGLES, 2048, 420)
        done = OUT / ('boss_%s_%d.glb' % (name, many))
        if a.again or not done.is_file():
            lighten(OUT / ('boss_%s.glb' % name), 'creature', many, texture, detail)
        return done

    with ThreadPoolExecutor(3) as pool:
        lighter = {}
        for name in names:
            full = OUT / ('boss_%s.glb' % name)
            if a.again or not full.is_file():
                picture = PICTURES / ('%s_%d.png' % (name, CHOSEN.get(name, 1)))
                glb, seconds = run(workflow.graph(upload(picture), 'trellis', 1024, a.seed))
                full.write_bytes(glb)
                print('%s: %.0f s' % (full.name, seconds), flush=True)
            lighter[name] = pool.submit(light, name)
        lighter = {name: job.result() for name, job in lighter.items()}
    for name in names:
        rigged = OUT / ('boss_%s_rigged.glb' % name)
        if name in THINGS or (rigged.is_file() and not a.again):
            continue
        done = subprocess.run([str(UNIRIG / '.venv/Scripts/python.exe'), 'local/rig.py', str(lighter[name]), str(rigged)], cwd=UNIRIG,
                              capture_output=True, text=True, encoding='utf-8', errors='replace')
        print('%s: %s' % (rigged.name, 'skeleton made' if rigged.is_file() else 'FAILED\n' + (done.stdout + done.stderr)[-1500:]), flush=True)


if __name__ == '__main__':
    main()
