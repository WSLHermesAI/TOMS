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
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import file_plan  # noqa: E402
import pack_glb  # noqa: E402

FAILS = []


def check(cond, msg):
    if not cond:
        FAILS.append(msg)
        print('FAIL:', msg)


def test_pack_glb():
    """pack_glb.py: a model's big picture gets smaller, everything else in it stays byte for byte."""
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
    out = pack_glb.pack(g, binary, 64, 88)
    tmp = tempfile.mkdtemp(prefix='pack_glb_')
    try:
        path = os.path.join(tmp, 'x.glb')
        with open(path, 'wb') as f:
            f.write(out)
        g2, b2 = pack_glb.read_glb(path)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    part = [b2[v['byteOffset']:v['byteOffset'] + v['byteLength']] for v in g2['bufferViews']]
    check(part[0] == mesh and part[2] == bones, 'the shape and the bones are untouched')
    check(all(v['byteOffset'] % 4 == 0 for v in g2['bufferViews']) and len(out) % 4 == 0, 'every part starts on 4 bytes')
    check(Image.open(io.BytesIO(part[1])).size == (64, 32) and len(part[1]) < len(pic), 'the picture is 64 wide, its shape kept')
    check(g2['buffers'][0]['byteLength'] <= len(b2), 'the buffer has the length it says')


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
                       'slime3d': {'model': 'actors3d/slime.glb'}, 'unused': {'model': 'actors3d/nobody.glb'}}})
        put(data, 'version.json', {'number': 7})
        cfg = {'exclude': ['fonts/**'], 'downloadable': ['actors3d/**', 'anim/**', 'atlas/**', 'sfx/**', 'music/**', 'stage3d/**', 'fx/**'],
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
        # the pages' ASTC copies (Settings > Download format): made by texturec, here already in the cache (newer than
        # the PNG), so no texturec is needed; each is packed (TOMSZ1 + size + zlib) and listed as a variant
        import struct, time, zlib
        astc = os.path.join(tmp, 'astc')
        for name in ('astc6x6', 'astc8x8'):
            put(astc, 'slime.%s.ktx' % name, 'KTX-' + name)
            later = time.time() + 10
            os.utime(os.path.join(astc, 'slime.%s.ktx' % name), (later, later))
        file_plan.main(['--media', media, '--data', data, '--code', os.path.join(tmp, 'nocode'), '--webp', webp,
                        '--out', out, '--core', core, '--astc-cache', astc, '--quiet'])
        lst3 = json.load(open(os.path.join(out, 'web_files.json')))
        check(lst3.get('variants', {}).get('astc6x6') == {'atlas/slime.webp': 'atlas/slime.astc6x6.ktxz'}, 'the 6x6 copy is a variant: %s' % lst3.get('variants'))
        check('atlas/slime.astc8x8.ktxz' in lst3['files'], 'the 8x8 copy is on the server list')
        check('atlas/game.webp' not in lst3.get('variants', {}).get('astc6x6', {}), 'a core page has no copy')
        packed = open(os.path.join(out, 'assets', 'atlas', 'slime.astc6x6.ktxz'), 'rb').read()
        check(packed[:6] == b'TOMSZ1' and struct.unpack('<Q', packed[6:14])[0] == len('KTX-astc6x6') and
              zlib.decompress(packed[14:]) == b'KTX-astc6x6', 'packed: TOMSZ1, the size, the KTX zlib-compressed')
        check(needs == lst3['needs'], 'the parts still name the WebP page (the game swaps in the copy)')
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
    print('file_plan_test: %s' % ('%d failed' % len(FAILS) if FAILS else 'ok'))
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main())
