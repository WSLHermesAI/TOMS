#!/usr/bin/env python3
"""file_plan.py -- which of the game's files the web build downloads when it first needs them, and which go into
toms_game.data (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md §3).

    python tools/web/file_plan.py --out <dir> [--webp <dir>] [--core <dir>] [--quiet]

  --out <dir>    writes <dir>/web_files.json (every downloadable file's md5 and size, and the files each part of the
                 game needs) and <dir>/assets/<path>: the server's copy of each downloadable file. Files no longer
                 listed are removed from <dir>/assets.
  --webp <dir>   the atlas pages as WebP (tools/web/pack_webp.py): "atlas/x.png" is served as "atlas/x.webp" from there
  --glb <dir>    the 3D models packed (tools/web/pack_glb.py): "actors3d/x.glb" is served from there, and its small copies
  --core <dir>   also lays out the core (what toms_game.data holds) as <dir>/media and <dir>/data, with web_files.json
                 in <dir>/media: the web build packs those two folders (src/game/CMakeLists.txt)
  --media / --data   the game's folders (default: assets/media, assets/data)
  --texturec <exe>   bgfx's texturec (built by any desktop preset): each downloadable atlas page also as ASTC
                     where that is smaller (docs/engine/32 §6), kept in --astc-cache (default <out>/../astc) and re-made
                     only when its PNG changes. Without it the cache's copies are used, else WebP only.

Three qualities (Settings > Graphics quality, docs/engine/32 §7; web_parts.json "quality"): the listed files are the high one
(Medium); "variants" names each file's copy in the small one (Low) and in the full one (High: the PC's models), and those for a
device that reads ASTC.

The parts ("needs" in web_files.json; the game asks for them, src/core/game/core/game_downloads.cpp):
  walk          walking any floor: stage3d.json (without its looks), the stage music (battle.json "music" "stage")
  fight         any battle: battle.json, special_moves.json, moves.json, weapon_play.json, combat.json, the looks
                (looks.json), web_parts.json "fight", and the sounds and music the battle code names (web_parts.json "fightSources")
  look/<name>   a floor look: stage3d/looks/<name>/ and its row in stage3d.json "looks"
  foe/<id>      an enemy (enemies.json): its entry, its look in looks.json (following "base"), its 3D fighter (actors3d.json)
  gear/<id>     an item (items.json): its entry, the 3D hero who holds it (actors3d.json)
  scene/<id>    a story scene (cinematics/<id>.json, docs/gameplay/48): its people in 3D and what they carry, its music
                and sounds, the monsters it fights
  story/<id>    a story of tower_run.json with its own figure of the hero (actors3d.json "heroOfStory") or somebody who climbs along
  town          the 3D town: town.json (its models, sky, the looks its ground wears), its people who are 3D (town_people.json)
Each part is followed through what its files name: a string that is a key of resources.json or a file under media;
an .anim's / .particle's "atlases"; an .animset's files; an .atlas's pages; a .glb's or .gltf's images.

A downloadable file (web_parts.json "downloadable") that no part reaches stays in the core, so nothing the game reads
is missing for good; so does whatever a core file names. The game still catches a file read before it was asked for
(the stream test, toms_game --stream-test=<dir>, docs/engine/26 §6.2).
"""
import argparse
import fnmatch
import hashlib
import json
import os
import re
import shutil
import struct
import sys
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pictures  # noqa: E402
import shared_folder  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CONFIG = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'web_parts.json')
LIST_NAME = 'web_files.json'


def norm(p):
    """'a/b/../c.anim' -> 'a/c.anim' (forward slashes); None when it leaves the folder."""
    out = []
    for part in p.replace('\\', '/').split('/'):
        if part in ('', '.'):
            continue
        if part == '..':
            if not out:
                return None
            out.pop()
        else:
            out.append(part)
    return '/'.join(out)


def match(rel, patterns):
    return any(fnmatch.fnmatchcase(rel, p) or (p.endswith('/**') and rel.startswith(p[:-2])) for p in patterns)


def read_json(path, default=None):
    try:
        with open(path, encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return default


def md5_of(path):
    h = hashlib.md5()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


class Plan:
    def __init__(self, media, data, webp=None, config=None, code_dir=None, glb=None):
        self.media, self.data, self.webp, self.glb = media, data, webp, glb
        self.cfg = config if config is not None else read_json(CONFIG, {})
        self.code_dir = code_dir
        man = read_json(os.path.join(media, 'resources.json'), {}) or {}
        self.manifest = {k: v.get('path', '') for k, v in man.get('resources', {}).items() if isinstance(v, dict)}
        self.files = {}   # served path under media -> its source file
        self.page_png = {}   # a page served as .webp -> its .png (the ASTC copies are made from it)
        for dp, _, fns in os.walk(media):
            for fn in fns:
                src = os.path.join(dp, fn)
                rel = os.path.relpath(src, media).replace(os.sep, '/')
                if match(rel, self.cfg.get('exclude', [])):
                    continue
                if webp and rel.startswith('atlas/') and rel.endswith('.png'):
                    twin = os.path.join(webp, os.path.basename(rel)[:-4] + '.webp')
                    if os.path.isfile(twin):   # the page as WebP (pack_webp.py); its .png stays out of the web
                        self.files[rel[:-4] + '.webp'] = twin
                        self.page_png[rel[:-4] + '.webp'] = src
                        continue
                if rel.startswith('atlas/') and rel.endswith('.png'):   # a page served as PNG (the Windows stream test)
                    self.page_png[rel] = src
                small = os.path.join(glb, rel) if glb and rel.endswith('.glb') else None
                self.files[rel] = small if small and os.path.isfile(small) else src
        self._deps = {}

    # ---- what a file or a piece of data names ----
    def served(self, rel):
        """A path as the web serves it (a page's .png -> its .webp); None when it is not a file there."""
        if rel is None:
            return None
        if rel in self.files:
            return rel
        if rel.endswith('.png') and rel[:-4] + '.webp' in self.files:
            return rel[:-4] + '.webp'
        return None

    def refs(self, value, base=''):
        """The media files a JSON value names: manifest keys, paths relative to `base` or to media."""
        out = set()
        stack = [value]
        while stack:
            v = stack.pop()
            if isinstance(v, dict):
                stack.extend(v.values())
            elif isinstance(v, list):
                stack.extend(v)
            elif isinstance(v, str) and 2 < len(v) < 300:
                p = self.manifest.get(v, v)
                for b in ((base, '') if base else ('',)):
                    s = self.served(norm(b + '/' + p if b else p))
                    if s:
                        out.add(s)
                        break
        return out

    def deps(self, rel):
        if rel in self._deps:
            return self._deps[rel]
        src, d, out = self.files[rel], os.path.dirname(rel), set()
        ext = os.path.splitext(rel)[1].lower()
        if rel in ('resources.json', LIST_NAME):   # lists of names, not files a reader needs with them
            self._deps[rel] = out
            return out
        try:
            if ext in ('.anim', '.animset', '.particle', '.json'):   # (.animset: a character + its weapons)
                out = self.refs(read_json(src, {}), d)
            elif ext == '.atlas':
                with open(src, encoding='utf-8', errors='replace') as f:
                    lines = [l.strip() for l in f]
                for i, l in enumerate(lines):   # a page: an image's name, then its "size:" line
                    if re.search(r'\.(png|jpg|jpeg|webp)$', l, re.I) and i + 1 < len(lines) and lines[i + 1].startswith('size:'):
                        s = self.served(norm(d + '/' + l if d else l))
                        if s:
                            out.add(s)
            elif ext in ('.glb', '.gltf'):
                g = self.gltf_json(src, ext)
                for img in (g or {}).get('images', []):
                    uri = img.get('uri')
                    if uri and not uri.startswith('data:'):
                        s = self.served(norm(d + '/' + uri if d else uri))
                        if s:
                            out.add(s)
        except OSError:
            pass
        out.discard(rel)
        self._deps[rel] = out
        return out

    @staticmethod
    def gltf_json(src, ext):
        if ext == '.gltf':
            return read_json(src, {})
        with open(src, 'rb') as f:
            head = f.read(20)
            if len(head) < 20 or head[:4] != b'glTF':
                return {}
            n = struct.unpack('<I', head[12:16])[0]
            return json.loads(f.read(n).decode('utf-8', 'replace'))

    def closure(self, files):
        out, todo = set(), list(files)
        while todo:
            f = todo.pop()
            if f in out or f not in self.files:
                continue
            out.add(f)
            todo.extend(self.deps(f))
        return out

    # ---- the parts ----
    def data_json(self, name):
        return read_json(os.path.join(self.data, name), {}) or {}

    def code_keys(self):
        """{fight: keys, core: keys}: the manifest keys the C++ names (toms::key::g_psz...), by the file naming them."""
        out = {'fight': set(), 'core': set()}
        if not self.code_dir or not os.path.isdir(self.code_dir):
            return out
        ident = {}
        hdr = os.path.join(self.code_dir, 'core', 'res_keys.h')
        if os.path.isfile(hdr):
            for line in open(hdr, encoding='utf-8'):
                m = re.match(r'\s*inline constexpr const char (g_psz\w+)\[\]\s*=\s*"([^"]+)"', line)
                if m:
                    ident[m.group(1)] = m.group(2)
        fight_src = self.cfg.get('fightSources', [])
        for dp, _, fns in os.walk(self.code_dir):
            for fn in fns:
                if not fn.endswith('.cpp') or fn.endswith('_test.cpp'):
                    continue
                text = open(os.path.join(dp, fn), encoding='utf-8', errors='replace').read()
                which = 'fight' if any(fnmatch.fnmatch(fn, p) for p in fight_src) else 'core'
                for m in re.finditer(r'toms::key::(g_psz\w+)', text):
                    if m.group(1) in ident:
                        out[which].add(ident[m.group(1)])
        return out

    def parts(self):
        stage3d = self.data_json('stage3d.json')
        battle = self.data_json('battle.json')
        looks = self.data_json('looks.json')
        enemies = self.data_json('enemies.json')
        items = self.data_json('items.json')
        keys = self.code_keys()
        p = {}
        walk = self.refs({k: v for k, v in stage3d.items() if k != 'looks'})
        walk |= self.refs(battle.get('music', {}).get('stage', ''))
        p['walk'] = walk
        fight = self.refs(battle)
        for name in ('special_moves.json', 'moves.json', 'weapon_play.json', 'combat.json'):
            fight |= self.refs(self.data_json(name))
        fight |= self.refs(looks.get('monster', {})) | self.refs(looks.get('player', {}))
        fight |= {s for s in (self.served(norm(f)) for f in self.cfg.get('fight', [])) if s}
        fight |= self.refs(sorted(keys['fight']))
        p['fight'] = fight
        for name, row in (stage3d.get('looks') or {}).items():
            folder = 'stage3d/looks/%s/' % name
            p['look/' + name] = {f for f in self.files if f.startswith(folder)} | self.refs(row)
        for eid, e in enemies.items():
            if not isinstance(e, dict):
                continue
            got = self.refs(e)
            look, seen = e.get('look', 'monster'), set()
            while isinstance(look, str) and look and look not in seen and isinstance(looks.get(look), dict):
                seen.add(look)
                got |= self.refs(looks[look])
                look = looks[look].get('base')
            p['foe/' + eid] = got
        for iid, it in items.items():
            if isinstance(it, dict):
                got = self.refs(it)
                if got:
                    p['gear/' + iid] = got
        cast = self.data_json('actors3d.json')   # the 3D hero by weapon, and the 3D monsters (docs/engine/29)
        actors = cast.get('actors') or {}
        for weapon, row in (cast.get('hero') or {}).items():
            p.setdefault('gear/' + weapon, set()).update(self.actor_files(actors, [row.get('battle'), row.get('walk')]))
        for monster, actor in (cast.get('monsters') or {}).items():
            p.setdefault('foe/' + monster, set()).update(self.actor_files(actors, [actor]))
        tower = self.data_json('tower_run.json')   # a story's own figure of him, and who climbs along (docs/gameplay/49)
        for story in tower.get('stories') or []:
            worn = [a for row in ((cast.get('heroOfStory') or {}).get(story.get('id')) or {}).values() for a in (row.get('battle'), row.get('walk'))]
            along = [((tower.get('friends') or {}).get(c.get('friend')) or {}).get('actor') for c in story.get('chapters') or [] if isinstance(c, dict)]
            got = self.actor_files(actors, worn + along)
            if got:
                p['story/' + story['id']] = got
        root = os.path.join(self.data, 'cinematics')   # the story's scenes (docs/gameplay/48)
        for dp, _, fns in os.walk(root):
            for fn in (f for f in fns if f.endswith('.json')):
                scene = read_json(os.path.join(dp, fn), {}) or {}
                got = self.refs(scene) | self.actor_files(actors, [c.get('actor') for c in (scene.get('cast') or {}).values() if isinstance(c, dict)])
                for step in scene.get('steps') or []:
                    for m in step.get('monsters') or []:
                        got |= p.get('foe/' + str(m.get('enemy') if isinstance(m, dict) else m), set())
                p['scene/' + os.path.relpath(os.path.join(dp, fn), root).replace(os.sep, '/')[:-5]] = got
        town, people = self.data_json('town.json'), self.data_json('town_people.json')   # the 3D town (docs/gameplay/39, 40)
        if town.get('models'):
            got = self.refs(town)
            for name in {g.get('look') for g in town.get('ground') or [] if isinstance(g, dict)}:
                got |= {f for f in self.files if f.startswith('stage3d/looks/%s/' % name)}
            worn = (cast.get('hero') or {}).get((town.get('hero') or {}).get('weapon')) or {}   # his 3D figure when his own weapon has none
            got |= self.actor_files(actors, [worn.get('battle')] + [r.get('actor') for r in people.get('people') or [] if isinstance(r, dict)])
            p['town'] = got
        song = self.refs(self.data_json('title_song.json'))   # the title's song (docs/gameplay/52)
        if song:
            p['song'] = song
        return {k: self.closure(v) for k, v in p.items()}, keys

    def actor_files(self, actors, names):
        """The files of 3D fighters (actors3d.json "actors"), each with what its "base" names and it does not name itself."""
        out = set()
        for name in names:
            row, seen = {}, set()
            while isinstance(name, str) and name not in seen and isinstance(actors.get(name), dict):
                seen.add(name)
                row = {**actors[name], **row}   # the actor's own field wins over its base's (actor_book.cpp)
                name = actors[name].get('base')
            out |= self.refs({k: row.get(k) for k in ('model', 'clips', 'attach', 'shot')})
        return out

    def copies(self, down, maker):
        """The files' other copies, by quality and device (docs/engine/32 §7), added to self.files:
        {"small.webp": {file: copy}, "high.astc": ..., "small.astc": ...}; a file not named there is the same in it."""
        out = {'small.webp': {}, 'high.astc': {}, 'small.astc': {}}
        size = lambda rel: os.path.getsize(self.files[rel])   # noqa: E731
        models = [f for f in sorted(down) if self.glb and f.endswith('.glb')]
        for f in models:   # packed already, one file a quality (tools/web/pack_glb.py)
            for name, tail in (('small.webp', '.small'), ('high.astc', '.high-astc'), ('small.astc', '.small-astc')):
                copy = f[:-4] + tail + '.glb'
                src = os.path.join(self.glb, copy)
                if os.path.isfile(src) and os.path.getsize(src) < size(f):
                    self.files[copy] = src
                    out[name][f] = copy
        full = {}   # the PC's models, larger (only those that differ)
        for f in models:
            copy = f[:-4] + '.full.glb'
            if os.path.isfile(os.path.join(self.glb, copy)):
                self.files[copy] = os.path.join(self.glb, copy)
                full[f] = copy
        rules, started = self.cfg.get('quality', {}), time.time()
        maker = maker if rules else None
        pages = [f for f in sorted(down) if f in self.page_png] if maker else []
        made = os.path.join(maker.cache, 'pages') if maker else None
        for f in [f for f in sorted(down) if f.endswith('.jpg')] if maker else []:   # the floors' painted pictures, small ones as WebP
            from PIL import Image
            with Image.open(self.files[f]) as im:
                data = maker.webp(im.convert('RGB'), rules['small']['pictureWebp'])
            if len(data) < size(f):
                copy = f[:-4] + '.small.webp'
                self.files[copy] = os.path.join(made, copy.replace('/', '_'))
                write_bytes_if_changed(self.files[copy], data)
                out['small.webp'][f] = copy
        if pages and maker.texturec:
            print('[file_plan] %d atlas pages as WebP and ASTC (kept in %s; the first time takes a minute or two)' % (len(pages), maker.cache), flush=True)

        def page(f):
            from PIL import Image
            with Image.open(self.page_png[f]) as im:
                im = im.convert('RGBA' if ('A' in im.getbands() or 'transparency' in im.info) else 'RGB')
            got = {}
            small = maker.webp(im, rules['small']['pageWebp'])
            big = maker.webp(im, rules['high']['pageWebp']) if not f.endswith('.webp') else None
            high = len(big) if big else size(f)
            if len(small) < high:
                got['small.webp'] = ('.small.webp', small)
            for q, limit in (('high', high), ('small', min(high, len(small)))):
                a = maker.smaller(im, limit, rules[q]['astcDb'])
                if a:
                    got[q + '.astc'] = ('.%s-astc.ktxz' % q, a[0])
            return f, got

        with ThreadPoolExecutor(4) as pool:   # (texturec itself uses several cores)
            for f, got in pool.map(page, pages):
                stem = os.path.splitext(f)[0]
                for name, (tail, data) in got.items():
                    copy, src = stem + tail, os.path.join(made, os.path.basename(stem) + tail)
                    write_bytes_if_changed(src, data)
                    self.files[copy] = src
                    out[name][f] = copy
        if pages and time.time() - started > 5:
            print('[file_plan] the pages took %.0f s' % (time.time() - started), flush=True)
        for f, copy in out['small.webp'].items():   # a device with ASTC takes the small WebP where ASTC is not smaller
            out['small.astc'].setdefault(f, copy)
        if full:   # the rest of it is as high; on a device with ASTC its pages too
            out['full.webp'] = full
            if out['high.astc']:
                out['full.astc'] = {**{f: c for f, c in out['high.astc'].items() if not f.endswith('.glb')}, **full}
        return {k: v for k, v in out.items() if v} if out['small.webp'] else {}

    def build(self, astc_cache=None, texturec=None):
        parts, keys = self.parts()
        cand = {f for f in self.files if match(f, self.cfg.get('downloadable', []))}
        reached = set().union(*parts.values()) if parts else set()
        core = (set(self.files) - (reached & cand)) | {f for f in self.files if match(f, self.cfg.get('core', []))}
        core |= self.refs(sorted(keys['core']))
        core = self.closure(core)   # what a core file names is in the core too
        down = (reached & cand) - core
        needs = {k: sorted(v & down) for k, v in sorted(parts.items()) if v & down}
        version = (read_json(os.path.join(self.data, 'version.json'), {}) or {}).get('number', 0)
        variants = self.copies(down, pictures.cPictures(texturec, astc_cache) if astc_cache else None)
        served = set(down) | {c for m in variants.values() for c in m.values()}
        files = {f: {'md5': md5_of(self.files[f]), 'bytes': os.path.getsize(self.files[f])} for f in sorted(served)}
        out = {'version': version, 'files': files, 'needs': needs}
        if variants:   # "variants": {"small.astc": {"atlas/x.webp": "atlas/x.small-astc.ktxz"}}: the file in that quality
            out['variants'] = {k: dict(sorted(v.items())) for k, v in sorted(variants.items())}
        return out, sorted(core)


def write_bytes_if_changed(path, data):
    if os.path.isfile(path) and open(path, 'rb').read() == data:
        return
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)


def sync_copy(src, dst):
    """Copies when the size or the time differs (a re-run copies only what changed)."""
    try:
        s, d = os.stat(src), os.stat(dst)
        if s.st_size == d.st_size and int(s.st_mtime) == int(d.st_mtime):
            return
    except OSError:
        pass
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(src, dst)


def mirror(pairs, folder):
    """folder holds exactly these {rel: src}; anything else in it is removed."""
    for rel, src in pairs.items():
        sync_copy(src, os.path.join(folder, rel))
    keep = {os.path.normcase(os.path.normpath(os.path.join(folder, r))) for r in pairs}
    for dp, dns, fns in os.walk(folder, topdown=False):
        for fn in fns:
            p = os.path.join(dp, fn)
            if os.path.normcase(os.path.normpath(p)) not in keep:
                os.remove(p)
        if dp != folder and not os.listdir(dp):
            os.rmdir(dp)


def write_if_changed(path, text):
    try:
        with open(path, encoding='utf-8') as f:
            if f.read() == text:
                return
    except OSError:
        pass
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def mb(n):
    return '%.2f MB' % (n / 1048576.0)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--media', default=os.path.join(ROOT, 'assets', 'media'))
    ap.add_argument('--data', default=os.path.join(ROOT, 'assets', 'data'))
    ap.add_argument('--code', default=os.path.join(ROOT, 'src', 'core', 'game'))
    ap.add_argument('--webp')
    ap.add_argument('--glb')
    ap.add_argument('--out', required=True)
    ap.add_argument('--core')
    ap.add_argument('--stamp')
    ap.add_argument('--texturec')
    ap.add_argument('--astc-cache')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args(argv)
    plan = Plan(a.media, a.data, a.webp, code_dir=a.code, glb=a.glb)
    astc_cache = a.astc_cache or os.path.join(os.path.dirname(os.path.abspath(a.out)), 'astc')
    texturec = os.path.abspath(a.texturec) if a.texturec and os.path.isfile(a.texturec) else None
    with shared_folder.cOnlyOne(astc_cache):   # both web builds keep the encoded pages in one folder
        lst, core = plan.build(astc_cache, texturec)
    text = json.dumps(lst, indent=1, sort_keys=True) + '\n'
    write_if_changed(os.path.join(a.out, LIST_NAME), text)
    mirror({f: plan.files[f] for f in lst['files']}, os.path.join(a.out, 'assets'))
    core_bytes = sum(os.path.getsize(plan.files[f]) for f in core)
    data_bytes = 0
    if a.core:
        mirror({f: plan.files[f] for f in core}, os.path.join(a.core, 'media'))
        write_if_changed(os.path.join(a.core, 'media', LIST_NAME), text)
        data = {}
        for dp, _, fns in os.walk(a.data):
            for fn in fns:
                src = os.path.join(dp, fn)
                data[os.path.relpath(src, a.data).replace(os.sep, '/')] = src
        mirror(data, os.path.join(a.core, 'data'))
    for dp, _, fns in os.walk(a.data):
        data_bytes += sum(os.path.getsize(os.path.join(dp, fn)) for fn in fns)
    if a.stamp:   # always written: its time is what the build compares
        os.makedirs(os.path.dirname(os.path.abspath(a.stamp)), exist_ok=True)
        with open(a.stamp, 'w') as f:
            f.write('ok\n')
    if not a.quiet:
        copies = {c for m in lst.get('variants', {}).values() for c in m.values()}   # the files' other copies: one is used
        own = [f for f in lst['files'] if f not in copies]
        down = sum(lst['files'][f]['bytes'] for f in own)
        print('[file_plan] core: %d media files %s + data %s; downloaded when needed: %d files %s (high quality, WebP)' %
              (len(core), mb(core_bytes), mb(data_bytes), len(own), mb(down)))
        for k, v in lst['needs'].items():
            print('  %-24s %4d files %s' % (k, len(v), mb(sum(lst['files'][f]['bytes'] for f in v))))
        for name, m in sorted(lst.get('variants', {}).items()):
            print('  as %-22s %s (%d files are other copies)' % (name, mb(sum(lst['files'][m.get(f, f)]['bytes'] for f in own)), len(m)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
