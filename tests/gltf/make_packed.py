#!/usr/bin/env python3
"""make_packed.py -- the packed copies of two test models (tools/web/pack_glb.py; docs/engine/32 §6), which
unit.gltf_model_test compares with their sources: python tests/gltf/make_packed.py (after a change of the packing)."""
import base64
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'tools', 'web'))
import pack_glb  # noqa: E402

for name in ('skin_tube', 'pbr_materials'):
    g = json.load(open(os.path.join(HERE, name + '.gltf'), encoding='utf-8'))
    binary, starts = b'', []
    for b in g['buffers']:
        binary += b'\0' * (-len(binary) % 4)
        starts.append(len(binary))
        binary += base64.b64decode(b['uri'].split(',', 1)[1])
    for v in g['bufferViews']:
        v['byteOffset'] = v.get('byteOffset', 0) + starts[v['buffer']]
        v['buffer'] = 0
    for i in g.get('images', []):   # a picture written into the text: into the binary part
        if 'uri' in i:
            data = base64.b64decode(i.pop('uri').split(',', 1)[1])
            binary += b'\0' * (-len(binary) % 4)
            i.update(bufferView=len(g['bufferViews']), mimeType='image/png')
            g['bufferViews'].append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(data)})
            binary += data
    g['buffers'] = [{'byteLength': len(binary)}]
    data, _ = pack_glb.pack(g, binary, 1024, {'webp': 90, 'bumpWebp': 90, 'astcDb': 99})
    with open(os.path.join(HERE, 'packed_%s.glb' % name), 'wb') as f:
        f.write(data)
    print(name, len(binary), '->', len(data), [u for _, u in pack_glb.uses(g).values()])
