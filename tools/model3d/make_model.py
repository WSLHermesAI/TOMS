#!/usr/bin/env python3
"""make_model.py -- makes 3D models (.glb) from pictures with the local ComfyUI (docs/engine/28_AI_3D_MODELS.md).

    python tools/model3d/make_model.py Build/art_out/town_3d/pictures/house_3_11.png --name house --kind building

Writes Build/art_out/models/<name>.glb (the full model, about 60,000 triangles) and <name>_<triangles>.glb, the light
one for the game (lighten.py). Nothing goes into the game until it is copied there; nothing is uploaded.

It starts the ComfyUI of AIGamestyle/_comfyui when nothing answers at 127.0.0.1:8188, and leaves it running.
Needs the model files of the document's section 2 (AIGamestyle/_pipeline/tools/DownloadModels).
"""
import argparse
import io
import json
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
import uuid
from pathlib import Path

from PIL import Image

from lighten import KINDS, lighten

ROOT = Path(__file__).resolve().parents[2]
COMFY = ROOT / 'AIGamestyle' / '_comfyui' / 'ComfyUI'
VENV_PY = COMFY / '.venv' / 'Scripts' / 'python.exe'
# ComfyUI's own workflow for both tools; it comes with ComfyUI (pip package comfyui-workflow-templates).
TEMPLATE = COMFY / '.venv/Lib/site-packages/comfyui_workflow_templates_json/templates/3d_pixal3d_trellis2_image_to_model.json'
SERVER = 'http://127.0.0.1:8188'
OUT = ROOT / 'Build' / 'art_out' / 'models'
FULL = 60000   # the full model's triangles
PRIMITIVES = ('INT', 'FLOAT', 'STRING', 'BOOLEAN', 'COMBO', 'COLOR')
SWITCH = 'ComfySwitchNode'
# Node numbers of the template: the switches between the tools (on: TRELLIS.2, off: Pixal3D), and its last node.
TOOL_SWITCHES = (314, 315, 318)
LAST_NODE = 285


def ask(path, data=None, headers=None):
    return urllib.request.urlopen(urllib.request.Request(SERVER + path, data, headers or {}), timeout=60).read()


def answering():
    try:
        ask('/system_stats')
        return True
    except OSError:
        return False


def start_server():
    print('starting ComfyUI (hidden) ...', flush=True)
    OUT.mkdir(parents=True, exist_ok=True)
    log = open(OUT / 'comfyui.log', 'w', encoding='utf-8', errors='replace')
    process = subprocess.Popen([str(VENV_PY), 'main.py', '--disable-auto-launch', '--port', SERVER.rsplit(':', 1)[1].strip('/'), '--disable-all-custom-nodes'],
                               cwd=COMFY, stdout=log, stderr=log, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    end = time.time() + 240
    while time.time() < end:
        if process.poll() is not None:
            sys.exit('ComfyUI stopped while starting: see Build/art_out/models/comfyui.log')
        if answering():
            return
        time.sleep(1)
    process.terminate()
    sys.exit('ComfyUI did not answer in 4 minutes: see Build/art_out/models/comfyui.log')


class Workflow:
    """The template (made for ComfyUI's page) as the graph its API takes, for one picture and one set of options."""

    def __init__(self, info):
        page = json.loads(TEMPLATE.read_text(encoding='utf-8'))
        if 'definitions' in page and page['definitions'].get('subgraphs') and not any(n['id'] == LAST_NODE for n in page['nodes']):
            page = next(s for s in page['definitions']['subgraphs'] if any(n['id'] == LAST_NODE for n in s['nodes']))
        self.info = info
        self.nodes = {n['id']: n for n in page['nodes']}
        self.links = {}
        for l in page['links']:
            self.links[l['id'] if isinstance(l, dict) else l[0]] = (l['origin_id'], l['origin_slot']) if isinstance(l, dict) else (l[1], l[2])
        if LAST_NODE not in self.nodes:
            sys.exit('ComfyUI\'s workflow changed (no node %d): %s' % (LAST_NODE, TEMPLATE))

    def graph(self, picture, tool, resolution, seed, spare=False):
        """spare: fur or moss has so much surface that baking its colours runs out of a 12 GB card's memory; baked without the dense mesh then."""
        self.trellis = tool == 'trellis'
        self.out = {}
        self.add(self.nodes[LAST_NODE])
        for node in self.out.values():
            kind, inputs = node['class_type'], node['inputs']
            if kind == 'LoadImage':
                inputs['image'] = picture
            elif kind == 'DecimateMesh':
                inputs['target_face_count'] = FULL
            elif kind == 'Trellis2UpsampleStage':
                inputs['target_resolution'] = resolution
            elif kind == 'BakeTextureFromVoxel' and spare:
                inputs.pop('reference_mesh', None)
                inputs['texture_size'] = 1024
            elif kind == 'KSampler':
                inputs['seed'] = seed
        self.out['save'] = {'class_type': 'SaveGLB', 'inputs': {'mesh': [str(LAST_NODE), 0], 'filename_prefix': 'model3d/model'}}
        return self.out

    def source(self, link):
        """What feeds a link: a value, or [node, slot]. Switches and previews are only for the page: look through them."""
        origin, slot = self.links[link]
        node = self.nodes[origin]
        if node['type'].startswith('Primitive'):
            return node['widgets_values'][0]
        if node['type'] in (SWITCH, 'PreviewImage', 'MaskPreview'):
            name = None
            if node['type'] == SWITCH:
                name = 'on_true' if self.trellis or origin not in TOOL_SWITCHES else 'on_false'
            return self.source(next(i['link'] for i in node['inputs'] if i.get('link') is not None and (name is None or i['name'] == name)))
        self.add(node)
        return [str(origin), slot]

    def add(self, node):
        key = str(node['id'])
        if key in self.out:
            return
        inputs = {}
        self.out[key] = {'class_type': node['type'], 'inputs': inputs}
        if node['type'] not in self.info:
            sys.exit('this ComfyUI has no node "%s": update ComfyUI' % node['type'])
        spec = self.info[node['type']]
        linked = {i['name']: i['link'] for i in node.get('inputs', []) if i.get('link') is not None}
        values = list(node.get('widgets_values') or [])

        def walk(specs, names, prefix=''):
            for name in names:
                kind = specs[name][0]
                options = specs[name][1] if len(specs[name]) > 1 else {}
                full = prefix + name
                dynamic = isinstance(kind, str) and 'DYNAMICCOMBO' in kind
                if (isinstance(kind, list) or kind in PRIMITIVES or dynamic) and not options.get('forceInput'):
                    value = values.pop(0) if values else options.get('default')
                    if options.get('control_after_generate') and values and values[0] in ('fixed', 'randomize', 'increment', 'decrement'):
                        values.pop(0)
                    inputs[full] = self.source(linked[full]) if full in linked else value
                    if dynamic:   # the chosen option brings its own inputs
                        for option in options['options']:
                            if option['key'] == value:
                                for group in ('required', 'optional'):
                                    walk(option['inputs'].get(group) or {}, list(option['inputs'].get(group) or {}), full + '.')
                elif full in linked:
                    inputs[full] = self.source(linked[full])

        for group in ('required', 'optional'):
            specs = spec['input'].get(group) or {}
            walk(specs, (spec.get('input_order') or {}).get(group) or list(specs))


def upload(picture):
    """Hands the picture to the local ComfyUI (its input folder); returns the name it keeps it under."""
    name, edge = 'model3d_%s.png' % uuid.uuid4().hex[:12], uuid.uuid4().hex
    png = io.BytesIO()
    Image.open(picture).save(png, 'PNG')
    body = ('--%s\r\nContent-Disposition: form-data; name="image"; filename="%s"\r\nContent-Type: image/png\r\n\r\n' % (edge, name)).encode()
    body += png.getvalue() + ('\r\n--%s--\r\n' % edge).encode()
    ask('/upload/image', body, {'Content-Type': 'multipart/form-data; boundary=' + edge})
    return name


def run(graph):
    """Runs a graph and returns (the .glb's bytes, seconds)."""
    try:
        job = json.loads(ask('/prompt', json.dumps({'prompt': graph}).encode(), {'Content-Type': 'application/json'}))['prompt_id']
    except urllib.error.HTTPError as e:
        sys.exit('ComfyUI refused the workflow (is a model file missing? docs/engine/28 section 2):\n' + e.read().decode()[:2000])
    start = time.time()
    while True:
        try:
            done = json.loads(ask('/history/' + job)).get(job)
        except OSError:
            if not answering():
                sys.exit('ComfyUI stopped while working: the card ran out of memory. Use --resolution 1024.')
            continue
        if done:
            break
        time.sleep(1)
    if done['status']['status_str'] != 'success':
        sys.exit('failed: ' + str([m for m in done['status']['messages'] if m[0] == 'execution_error'])[:2000])
    files = [f for out in done['outputs'].values() for group in out.values() if isinstance(group, list) for f in group if isinstance(f, dict)]
    f = next(f for f in files if f.get('filename', '').endswith('.glb'))
    query = urllib.parse.urlencode({'filename': f['filename'], 'subfolder': f.get('subfolder', ''), 'type': f.get('type', 'output')})
    return ask('/view?' + query), time.time() - start


def main():
    ap = argparse.ArgumentParser(description='Makes a 3D model from a picture (docs/engine/28_AI_3D_MODELS.md).')
    ap.add_argument('picture', help='one object on a plain background, all of it in the picture')
    ap.add_argument('--name', help='the file\'s name (default: the picture\'s)')
    ap.add_argument('--tool', choices=('trellis', 'pixal'), default='trellis', help='TRELLIS.2 or Pixal3D')
    ap.add_argument('--kind', choices=tuple(KINDS), required=True, help='how the light copy is made (lighten.py)')
    ap.add_argument('--triangles', type=int, help='the light copy\'s; default: %s' % ', '.join('%s %d' % k for k in KINDS.items()))
    ap.add_argument('--texture', type=int, default=1024, help='the textures\' size')
    ap.add_argument('--resolution', type=int, default=1024, help='the shape\'s; above 1024 a 12 GB card can run out of memory')
    ap.add_argument('--seed', type=int, default=42, help='another number: another try')
    ap.add_argument('--out', type=Path, default=OUT)
    args = ap.parse_args()
    if not Path(args.picture).is_file():
        sys.exit('no picture: ' + args.picture)
    if not TEMPLATE.is_file():
        sys.exit('ComfyUI\'s workflow is missing (update ComfyUI): %s' % TEMPLATE)
    if not answering():
        start_server()
    workflow = Workflow(json.loads(ask('/object_info')))
    picture = upload(args.picture)
    args.out.mkdir(parents=True, exist_ok=True)
    glb, seconds = run(workflow.graph(picture, args.tool, args.resolution, args.seed))
    path = args.out / ((args.name or Path(args.picture).stem) + '.glb')
    path.write_bytes(glb)
    print('%s: the full model, %.1f MB, %.0f s' % (path, len(glb) / 1e6, seconds), flush=True)
    lighten(path, args.kind, args.triangles, args.texture)


if __name__ == '__main__':
    main()
