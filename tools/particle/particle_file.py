#!/usr/bin/env python3
"""particle_file.py -- writes a .particle file: one emitter a line, no other spaces (docs/engine/07 section 3). With a line for every
number battle.particle was 1.1 MB, 60% of it spaces and line ends (the owner, 2026-12-28). The particle editor writes the same
layout (f_ParticlesToJson, src/core/engine/particle/particle_json.cpp). Every tool that makes effects saves through f_save.

    python tools/particle/particle_file.py FILE...      rewrites the files in this layout, their contents unchanged
"""
import json
import sys


def f_text(data):
    def one(value):
        return json.dumps(value, separators=(',', ':'), ensure_ascii=False)

    head = ''.join(' %s:%s,\n' % (one(k), one(v)) for k, v in data.items() if k != 'effects')
    effects = []
    for effect in data.get('effects', []):
        start = ''.join('%s:%s,' % (one(k), one(v)) for k, v in effect.items() if k != 'emitters')
        emitters = ',\n'.join('   ' + one(e) for e in effect.get('emitters', []))
        effects.append('  {%s"emitters":[%s]}' % (start, '\n%s\n  ' % emitters if emitters else ''))
    return '{\n%s "effects":[%s]\n}\n' % (head, '\n%s\n ' % ',\n'.join(effects) if effects else '')


def f_save(path, data):
    text = f_text(data)
    if json.loads(text) != data:
        raise ValueError('%s: the text does not read back as the data' % path)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


if __name__ == '__main__':
    for name in sys.argv[1:]:
        with open(name, encoding='utf-8') as file:
            f_save(name, json.load(file))
        print(name)
