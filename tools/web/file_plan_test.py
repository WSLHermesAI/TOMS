#!/usr/bin/env python3
"""file_plan_test.py -- tools/web/file_plan.py on a small made-up game (test tools.file_plan; docs/engine/26 §6.1).

Checks: each part reaches its files through keys, paths, an .anim's atlases and an .atlas's pages; a page is served as
its .webp; a shared file stays downloadable; an unreached downloadable file and whatever a core file names stay in the
core; the excluded files are nowhere; the md5s; the server folder and the core folder; a second run removes what the
list dropped.
"""
import hashlib
import json
import os
import shutil
import struct
import sys
import tempfile
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import file_plan  # noqa: E402
import pack_glb  # noqa: E402

FAILS = []


def check(cond, msg):
    if not cond:
        FAILS.append(msg)
        print('FAIL:', msg)


def test_pack_glb():
    """pack_glb.py: a model's picture gets smaller, what is no list of numbers stays byte for byte."""
    import io
    from PIL import Image
    noise = Image.effect_noise((256, 128), 60).convert('RGB')
    big = io.BytesIO()
    noise.save(big, 'JPEG', quality=95)
    pic, mesh, bones = big.getvalue(), bytes(range(99)), b'bones' * 7
    pad = lambda b: b + b'\0' * (-len(b) % 4)   # noqa: E731
    views, binary = [], b''
    for b in (mesh, pic, bones):
        views.append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(b)})
        binary += pad(b)
    g = {'asset': {'version': '2.0'}, 'buffers': [{'byteLength': len(binary)}], 'bufferViews': views,
         'images': [{'bufferView': 1, 'mimeType': 'image/jpeg'}], 'textures': [{'source': 0}],
         'materials': [{'normalTexture': {'index': 0}}]}
    rule = {'webp': 85, 'bumpWebp': 85, 'bump': 0.5, 'astcDb': 28}
    data, astcs = pack_glb.pack(g, binary, 64, rule)
    check(data[:6] == b'TOMSG1' and len(data) < len(binary) and astcs == 0, 'packed, and smaller')
    raw = zlib.decompress(data[14:])
    check(struct.unpack('<Q', data[6:14])[0] == len(raw), 'its size unpacked')
    n, streams = struct.unpack('<II', raw[:8])
    g2, at, part = json.loads(raw[8:8 + n]), 8 + n, []
    for _ in range(streams):   # (none of these views belongs to a list of numbers: all as they are)
        kind, _, _, _, size = struct.unpack('<BBBxII', raw[at:at + 12])
        check(kind == pack_glb.RAW, 'a view of no list is kept as it is')
        part.append(raw[at + 12:at + 12 + size])
        at += 12 + size
    check(part[0] == mesh and part[2] == bones and at == len(raw), 'the shape and the bones are untouched')
    check(all(v['byteOffset'] % 4 == 0 for v in g2['bufferViews']), 'every part starts on 4 bytes')
    check(Image.open(io.BytesIO(part[1])).size == (32, 16) and g2['images'][0]['mimeType'] == 'image/webp', 'the bump map: half of 64 wide, its shape kept, WebP')

    class cFake:   # an encoder whose ASTC is smaller than any WebP
        def smaller(self, image, limit, least_db, mips=False):
            return b'TOMSZ1', '8x8'
    check(pack_glb.pack(g, binary, 64, rule, cFake())[1] == 0, 'a bump map is never ASTC')
    g['materials'] = [{'pbrMetallicRoughness': {'baseColorTexture': {'index': 0}}}]
    check(pack_glb.pack(g, binary, 64, rule, cFake())[1] == 1, 'a colour picture is, when it is smaller')


def test_numbers():
    """The lists of numbers come back: whole ones exactly, rounded ones close (packed_model.cpp reads them the same way)."""
    import numpy as np
    rng = np.random.default_rng(1)

    def read(body, rows, comps, width):
        b = np.frombuffer(body, np.uint8).reshape(comps, width, rows).astype(np.uint64)
        z = sum(b[:, i] << np.uint64(8 * i) for i in range(width)).astype(np.int64)
        return (np.cumsum(np.where(z & 1, -(z >> 1) - 1, z >> 1), axis=1) % (1 << (8 * width))).T
    for width in (1, 2, 4):
        v = rng.integers(0, 1 << (8 * width), (50, 3))
        check((read(pack_glb.columns(v, width), 50, 3, width) == v).all(), 'whole numbers of %d bytes' % width)
    pos = rng.random((40, 3)).astype('<f4') * 2 - 1
    s = pack_glb.pack_view(pos.tobytes(), {'type': 'VEC3', 'componentType': 5126, 'count': 40}, 'POSITION')
    kind, comps, width, rows, size = struct.unpack('<BBBxII', s[:12])
    lo, step = np.frombuffer(s[12:36], '<f4').reshape(3, 2).T
    back = lo + read(s[36:], rows, comps, width) * step
    check(kind == pack_glb.ROUNDED and size == len(s) - 36 and np.abs(back - pos).max() < 0.0002, 'positions rounded finely')


def put(root, rel, text):
    p = os.path.join(root, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, 'w', encoding='utf-8') as f:
        f.write(text if isinstance(text, str) else json.dumps(text))


def main():
    tmp = tempfile.mkdtemp(prefix='toms_file_plan_')
    try:
        media, data, webp, out, core = (os.path.join(tmp, n) for n in ('media', 'data', 'webp', 'out', 'core'))
        put(media, 'resources.json', {'resources': {
            'sfx.hit': {'type': 'file', 'path': 'sfx/hit.ogg'},
            'sfx.click': {'type': 'file', 'path': 'sfx/click.ogg'},
            'music.walk': {'type': 'file', 'path': 'music/walk.ogg'}}})
        put(media, 'ui/hud.rml', '<rml/>')
        put(media, 'atlas/game.atlas', 'game.png\nsize: 4, 4\n')
        put(media, 'atlas/game.png', 'PNG')
        put(media, 'atlas/slime.atlas', 'slime.png\nsize: 4, 4\nfilter: Linear\nslime_body\n  bounds: 0, 0, 4, 4\n')
        put(media, 'atlas/slime.png', 'PNG')
        put(media, 'anim/slime.anim', {'atlases': ['../atlas/slime.atlas'], 'clips': []})
        put(media, 'anim/hero_bow.anim', {'atlases': ['../atlas/game.atlas']})
        put(media, 'anim/unused.anim', {'atlases': []})
        put(media, 'anim/npc.anim', {'atlases': ['../atlas/npcs.atlas']})   # a core file naming another
        put(media, 'atlas/npcs.atlas', 'npcs.png\nsize: 2, 2\n')
        put(media, 'atlas/npcs.png', 'PNG')
        put(media, 'sfx/hit.ogg', 'OGG1')
        put(media, 'sfx/click.ogg', 'OGG2')
        put(media, 'music/walk.ogg', 'OGG3')
        put(media, 'stage3d/looks/forest/top_c.jpg', 'JPG')
        put(media, 'fonts/ui.otf', 'FONT')
        put(media, 'fx/battle.particle', {'atlases': ['../atlas/game.atlas']})
        put(media, 'anim/monster_battle.anim', {'atlases': []})
        put(webp, 'slime.webp', 'WEBP')
        put(webp, 'game.webp', 'WEBP0')
        put(data, 'stage3d.json', {'looks': {'forest': {'light': 1}}})
        put(data, 'battle.json', {'music': {'stage': 'music.walk'}, 'hit': 'sfx.hit'})
        put(data, 'looks.json', {'monster': {}, 'slimy': {'base': 'monster', 'character': 'anim/slime.anim'}})
        put(data, 'enemies.json', {'slime': {'look': 'slimy'}, 'bat': {'look': 'slimy'}})
        put(media, 'anim/sets/sword.animset', {'character': '../hero_swing.anim', 'held': '../weapons/sword.anim'})
        put(media, 'anim/hero_swing.anim', {'atlases': ['../atlas/game.atlas']})
        put(media, 'anim/weapons/sword.anim', {'atlases': ['../../atlas/weapon_sword.atlas']})
        put(media, 'atlas/weapon_sword.atlas', 'weapon_sword.png\nsize: 2, 2\n')
        put(media, 'atlas/weapon_sword.png', 'PNG')
        put(data, 'items.json', {'bow': {'battleAnim': {'character': 'anim/hero_bow.anim'}},
                                 'sword': {'battleAnim': {'set': 'anim/sets/sword.animset'}}})
        for f in ('hero', 'hero_walk', 'sword_clips', 'sword', 'arrow', 'slime', 'nobody'):   # the 3D fighters
            put(media, 'actors3d/%s.glb' % f, 'GLB ' + f)
        put(data, 'actors3d.json', {
            'hero': {'sword': {'battle': 'hero_sword', 'walk': 'hero_sword_walk'}}, 'monsters': {'slime': 'slime3d'},
            'actors': {'hero': {'model': 'actors3d/hero.glb', 'shot': {'model': 'actors3d/arrow.glb'}},
                       'hero_sword': {'base': 'hero', 'clips': 'actors3d/sword_clips.glb', 'attach': [{'model': 'actors3d/sword.glb'}]},
                       'hero_sword_walk': {'base': 'hero_sword', 'model': 'actors3d/hero_walk.glb'},
                       'slime3d': {'model': 'actors3d/slime.glb'}, 'baker3d': {'model': 'actors3d/baker.glb'}, 'unused': {'model': 'actors3d/nobody.glb'}}})
        for f in ('house', 'sky'):   # the 3D town
            put(media, 'town/%s.glb' % f, 'GLB ' + f)
        put(media, 'actors3d/baker.glb', 'GLB baker')
        put(media, 'stage3d/looks/sand/ground.jpg', 'JPG2')
        put(data, 'town.json', {'hero': {'weapon': 'sword'}, 'models': {'house': {'model': 'town/house.glb'}}, 'stage': {'sky': 'town/sky.glb'}, 'ground': [{'look': 'sand'}]})
        put(data, 'town_people.json', {'people': [{'actor': 'baker3d'}, {'sprite': 'npc'}]})
        put(data, 'version.json', {'number': 7})
        cfg = {'exclude': ['fonts/**'], 'downloadable': ['actors3d/**', 'anim/**', 'atlas/**', 'sfx/**', 'music/**', 'stage3d/**', 'fx/**', 'town/**'],
               'core': ['atlas/game.*', 'anim/npc.anim'], 'fight': ['fx/battle.particle', 'anim/monster_battle.anim'], 'fightSources': []}
        put(tmp, 'web_parts.json', cfg)
        file_plan.CONFIG = os.path.join(tmp, 'web_parts.json')
        rc = file_plan.main(['--media', media, '--data', data, '--code', os.path.join(tmp, 'nocode'), '--webp', webp,
                             '--out', out, '--core', core, '--quiet'])
        check(rc == 0, 'runs')
        lst = json.load(open(os.path.join(out, 'web_files.json')))
        files, needs = lst['files'], lst['needs']
        check(lst['version'] == 7, 'the version from data/version.json')
        check(needs.get('foe/slime') == ['actors3d/slime.glb', 'anim/slime.anim', 'atlas/slime.atlas', 'atlas/slime.webp'],
              'a foe: its 3D fighter, its look\'s clip, the clip\'s atlas, the page as .webp: %s' % needs.get('foe/slime'))
        check(needs.get('foe/bat') == needs.get('foe/slime')[1:], 'a shared clip is in both foes, the 3D fighter in its own only')
        check([f for f in needs.get('gear/sword', []) if f.startswith('actors3d/')] ==
              ['actors3d/%s.glb' % f for f in ('arrow', 'hero', 'hero_walk', 'sword', 'sword_clips')],
              'gear: the 3D hero who holds it, in battle and walking, through "base": %s' % needs.get('gear/sword'))
        check('actors3d/nobody.glb' not in files, 'a 3D fighter nobody is played by: core')
        check(needs.get('look/forest') == ['stage3d/looks/forest/top_c.jpg'], 'a look: its folder')
        check({'town/house.glb', 'town/sky.glb', 'actors3d/baker.glb', 'actors3d/hero_walk.glb', 'stage3d/looks/sand/ground.jpg'} <= set(needs.get('town', []))
              and 'actors3d/slime.glb' not in needs['town'], 'the town: its models, sky, ground and 3D people: %s' % needs.get('town'))
        check(needs.get('walk') == ['music/walk.ogg'], 'walk: the stage music by its key')
        check('sfx/hit.ogg' in needs.get('fight', []) and 'fx/battle.particle' in needs.get('fight', []), 'fight: battle.json\'s sound, the config\'s files')
        check('anim/hero_bow.anim' in needs.get('gear/bow', []), 'gear: the weapon\'s clip')
        check({'anim/sets/sword.animset', 'anim/hero_swing.anim', 'anim/weapons/sword.anim', 'atlas/weapon_sword.atlas'} <=
              set(needs.get('gear/sword', [])), 'gear: an animation set, its character, its weapon and the weapon\'s atlas: %s'
              % needs.get('gear/sword'))
        check('atlas/game.webp' not in files and 'atlas/game.atlas' not in files, 'a core page is not downloaded')
        check('anim/unused.anim' not in files and 'sfx/click.ogg' not in files, 'nothing reaches it: core')
        check('atlas/npcs.atlas' not in files and 'atlas/npcs.webp' not in files, 'what a core file names: core')
        check('atlas/slime.png' not in files, 'the .png of a WebP page is not served')
        check(files['sfx/hit.ogg']['md5'] == hashlib.md5(b'OGG1').hexdigest() and files['sfx/hit.ogg']['bytes'] == 4, 'md5 and size')
        check(os.path.isfile(os.path.join(out, 'assets', 'atlas', 'slime.webp')), 'the server copy')
        for rel in ('ui/hud.rml', 'atlas/game.webp', 'anim/unused.anim', 'sfx/click.ogg', 'web_files.json'):
            check(os.path.isfile(os.path.join(core, 'media', rel)), 'in the core: ' + rel)
        for rel in ('fonts/ui.otf', 'anim/slime.anim', 'atlas/game.png'):
            check(not os.path.exists(os.path.join(core, 'media', rel)), 'not in the core: ' + rel)
        check(os.path.isfile(os.path.join(core, 'data', 'battle.json')), 'the data in the core')
        check(not any('fonts' in k for k in files), 'excluded: nowhere')
        # the two qualities (docs/engine/32 §7): the page as a small WebP, and as ASTC where that is smaller (made before by
        # texturec: here already in the cache, so none is needed); the model's small copy from pack_glb.py's folder
        from PIL import Image
        import pictures
        noise = Image.effect_noise((64, 64), 40).convert('RGB')
        noise.save(os.path.join(media, 'atlas', 'slime.png'))
        full = pictures.webp(noise, 90)
        with open(os.path.join(webp, 'slime.webp'), 'wb') as f:
            f.write(full)
        os.remove(os.path.join(media, 'atlas', 'weapon_sword.png'))   # (not a picture: only the slime's page is made)
        rules = {'high': {'pageWebp': 90, 'astcDb': 36}, 'small': {'pageWebp': 70, 'pictureWebp': 70, 'astcDb': 28}}
        put(tmp, 'web_parts.json', dict(cfg, quality=rules))
        glb = os.path.join(tmp, 'glb')
        for tail, text in (('', 'PACKED BIG'), ('.small', 'PACKED')):
            put(glb, 'actors3d/slime%s.glb' % tail, text)
        astc = os.path.join(tmp, 'astc')
        name = hashlib.md5(('%s %s' % (noise.mode, noise.size)).encode() + noise.tobytes()).hexdigest()
        for block, db in (('8x8', 30.0), ('6x6', None)):
            put(astc, '%s.%s.ktx' % (name, block), 'KTX-' + block)
            put(astc, '%s.%s.json' % (name, block), {'db': db})
        os.remove(os.path.join(media, 'stage3d', 'looks', 'forest', 'top_c.jpg'))
        noise.save(os.path.join(media, 'stage3d', 'looks', 'forest', 'top_c.jpg'), quality=95)
        os.remove(os.path.join(media, 'stage3d', 'looks', 'sand', 'ground.jpg'))
        file_plan.main(['--media', media, '--data', data, '--code', os.path.join(tmp, 'nocode'), '--webp', webp, '--glb', glb,
                        '--out', out, '--core', core, '--astc-cache', astc, '--quiet'])
        lst3 = json.load(open(os.path.join(out, 'web_files.json')))
        var = lst3.get('variants', {})
        check(var.get('small.webp') == {'atlas/slime.webp': 'atlas/slime.small.webp', 'actors3d/slime.glb': 'actors3d/slime.small.glb',
                                        'stage3d/looks/forest/top_c.jpg': 'stage3d/looks/forest/top_c.small.webp'}, 'the small copies: %s' % var.get('small.webp'))
        check(var.get('high.astc') == {'atlas/slime.webp': 'atlas/slime.high-astc.ktxz'}, 'high, ASTC: the page only: %s' % var.get('high.astc'))
        check(var.get('small.astc') == dict(var['small.webp'], **{'atlas/slime.webp': 'atlas/slime.small-astc.ktxz'}),
              'small, ASTC: the small WebP where there is no ASTC: %s' % var.get('small.astc'))
        served = lambda rel: open(os.path.join(out, 'assets', rel), 'rb').read()   # noqa: E731
        for rel, text in (('atlas/slime.high-astc.ktxz', b'KTX-6x6'), ('atlas/slime.small-astc.ktxz', b'KTX-8x8')):
            packed = served(rel)   # 8x8 at 30 dB is good enough for the small one, not for the high one
            check(packed[:6] == b'TOMSZ1' and struct.unpack('<Q', packed[6:14])[0] == len(text) and zlib.decompress(packed[14:]) == text,
                  '%s: TOMSZ1, the size, the KTX zlib-compressed' % rel)
        check(served('actors3d/slime.glb') == b'PACKED BIG' and served('actors3d/slime.small.glb') == b'PACKED', 'the packed models are served')
        check(all(lst3['files'][c]['bytes'] < lst3['files'][f]['bytes'] for m in var.values() for f, c in m.items()), 'a copy is always smaller')
        needs = lst3['needs']
        check(needs.get('foe/slime') == ['actors3d/slime.glb', 'anim/slime.anim', 'atlas/slime.atlas', 'atlas/slime.webp'], 'the parts still name the high files')
        # the next run: the bat gone, the slime's clip dropped -> removed from the server folder
        put(data, 'enemies.json', {})
        file_plan.main(['--media', media, '--data', data, '--code', os.path.join(tmp, 'nocode'), '--webp', webp,
                        '--out', out, '--core', core, '--quiet'])
        lst2 = json.load(open(os.path.join(out, 'web_files.json')))
        check('anim/slime.anim' not in lst2['files'], 'no foe reaches it now')
        check(not os.path.exists(os.path.join(out, 'assets', 'anim', 'slime.anim')), 'gone from the server folder')
        check(os.path.isfile(os.path.join(core, 'media', 'anim', 'slime.anim')), 'and in the core instead')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    test_pack_glb()
    test_numbers()
    print('file_plan_test: %s' % ('%d failed' % len(FAILS) if FAILS else 'ok'))
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main())
