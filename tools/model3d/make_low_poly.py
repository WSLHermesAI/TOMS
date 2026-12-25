#!/usr/bin/env python3
"""make_low_poly.py -- common monsters as 3D models with very few triangles, up to the skeleton (docs/engine/31_LOW_POLY_MONSTERS.md).

    python tools/model3d/make_low_poly.py [capling] [mittenpip] [bonekit] [--triangles 800] [--again]       (all of them without a name)

As make_bosses.py, but a common monster gets 800 triangles and a 512 texture where a boss has 14,000 and 2048. The small shapes the
triangles cannot hold are baked into the normal map; the game rounds the outline when it loads ("smooth" in actors3d.json).
Reads the pictures of paint_bosses.py. Writes Build/art_out/models/mon_<name>.glb, mon_<name>_<triangles>.glb and
mon_<name>_<triangles>_rigged.glb. The next step is make_actors_3d.py <name>.
"""
import argparse
import json
import subprocess
import time
from concurrent.futures import ThreadPoolExecutor

from lighten import lighten
from make_bosses import UNIRIG
from make_model import OUT, Workflow, answering, ask, run, start_server, upload
from monster_designs import DESIGNS
from paint_bosses import LOW_POLY
from paint_bosses import OUT as PICTURES

TRIANGLES = 800
TEXTURE = 512


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='*', metavar='name', help=', '.join(LOW_POLY))
    p.add_argument('--triangles', type=int, default=TRIANGLES)
    p.add_argument('--texture', type=int, default=TEXTURE)
    p.add_argument('--again', action='store_true', help='make the light copy and the skeleton anew (the full model is kept)')
    p.add_argument('--seed', type=int, default=42)
    p.add_argument('--spare', action='store_true', help='for fur or moss that runs out of the card\'s memory (make_model.py)')
    a = p.parse_args()

    def make_light(name):
        light = OUT / ('mon_%s_%d.glb' % (name, a.triangles))
        rigged = OUT / ('mon_%s_%d_rigged.glb' % (name, a.triangles))
        if a.again or not light.is_file():
            start = time.time()
            lighten(OUT / ('mon_%s.glb' % name), 'creature', a.triangles, a.texture)
            print('%s: lighter in %.0f s' % (name, time.time() - start), flush=True)
        return name, light, rigged

    def rig(name, light, rigged):   # one at a time: the graphics card
        if rigged.is_file() and not a.again:
            return
        rigged.unlink(missing_ok=True)
        start = time.time()
        done = subprocess.run([str(UNIRIG / '.venv/Scripts/python.exe'), 'local/rig.py', str(light), str(rigged)], cwd=UNIRIG,
                              capture_output=True, text=True, encoding='utf-8', errors='replace')
        print('%s: %s' % (rigged.name, 'skeleton in %.0f s' % (time.time() - start) if rigged.is_file() else 'FAILED\n' + (done.stdout + done.stderr)[-1500:]), flush=True)

    with ThreadPoolExecutor(3) as pool:
        jobs = []
        workflow = None
        for name in a.names or [*LOW_POLY, *DESIGNS]:
            full = OUT / ('mon_%s.glb' % name)
            if not full.is_file():
                if not workflow:
                    if not answering():
                        start_server()
                    workflow = Workflow(json.loads(ask('/object_info')))
                glb, seconds = run(workflow.graph(upload(PICTURES / (name + '_1.png')), 'trellis', 1024, a.seed, a.spare))
                full.write_bytes(glb)
                print('%s: %.0f s, %.1f MB' % (full.name, seconds, len(glb) / 1e6), flush=True)
            jobs.append(pool.submit(make_light, name))
            while jobs and jobs[0].done():   # what is ready gets its skeleton between two models: each monster is finished early
                rig(*jobs.pop(0).result())
        for job in jobs:
            rig(*job.result())


if __name__ == '__main__':
    main()
