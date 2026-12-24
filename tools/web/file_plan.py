#!/usr/bin/env python3
"""file_plan.py -- which of the game's files the web build downloads when it first needs them, and which go into
toms_game.data (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md §3).

    python tools/web/file_plan.py --out <dir> [--webp <dir>] [--core <dir>] [--quiet]

  --out <dir>    writes <dir>/web_files.json (every downloadable file's md5 and size, and the files each part of the
                 game needs) and <dir>/assets/<path>: the server's copy of each downloadable file. Files no longer
                 listed are removed from <dir>/assets.
  --webp <dir>   the atlas pages as WebP (tools/web/pack_webp.py): "atlas/x.png" is served as "atlas/x.webp" from there
  --glb <dir>    the 3D fighters' files with smaller pictures (tools/web/pack_glb.py): "actors3d/x.glb" is served from there
  --core <dir>   also lays out the core (what toms_game.data holds) as <dir>/media and <dir>/data, with web_files.json
                 in <dir>/media: the web build packs those two folders (src/game/CMakeLists.txt)
  --media / --data   the game's folders (default: assets/media, assets/data)
  --texturec <exe>   bgfx's texturec (built by any desktop preset): each downloadable atlas page also as ASTC 6x6 and
                     8x8 (Settings > Download format, docs/engine/26 §4.6), kept in --astc-cache (default <out>/../astc)
                     and re-made only when its PNG changes. Without it the cache's copies are used, else WebP only.

The parts ("needs" in web_files.json; the game asks for them, src/core/game/core/game_downloads.cpp):
  walk          walking any floor: stage3d.json (without its looks), the stage music (battle.json "music" "stage")
  fight         any battle: battle.json, special_moves.json, moves.json, weapon_play.json, combat.json, the "monster"
                look, web_parts.json "fight", and the sounds and music the battle code names (web_parts.json "fightSources")
  look/<name>   a floor look: stage3d/looks/<name>/ and its row in stage3d.json "looks"
  foe/<id>      an enemy (enemies.json): its entry, its look in looks.json (following "base"), its 3D fighter (actors3d.json)
  gear/<id>     an item (items.json): its entry (a weapon's battle clips), the 3D hero who holds it (actors3d.json)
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
import subprocess
import sys
import time
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CONFIG = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'web_parts.json')
LIST_NAME = 'web_files.json'
# The atlas pages' other formats (Settings > Download format): name -> texturec's -t. A copy is "<page>.<name>.ktxz":
# ASTC_MAGIC, the KTX file's size (8 bytes, little-endian), the KTX file zlib-compressed (a page's empty blocks shrink
# to almost nothing; the game unpacks it with stb_image's zlib, resource_types.cpp).
ASTC_FORMATS = {'astc8x8': 'ASTC8x8', 'astc6x6': 'ASTC6x6'}
ASTC_MAGIC = b'TOMSZ1'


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
        self.media, self.data, self.webp = media, data, webp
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
                small = os.path.join(glb, os.path.basename(rel)) if glb and rel.startswith('actors3d/') else None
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
        fight |= self.refs(looks.get('monster', {}))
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

    def astc_copies(self, pages, cache, texturec):
        """{format: {page: copy}} for the downloadable pages, the copies added to self.files.
        Encoding is slow (about 5 s a page and format), so each one is said on the console as it starts and ends."""
        out = {}
        jobs = []   # (page, png, stem, format name, texturec's format, .ktx): each copy, in order
        for page in sorted(pages):
            png = self.page_png.get(page)
            if not png:
                continue
            stem = os.path.splitext(os.path.basename(page))[0]
            for name, tex_fmt in ASTC_FORMATS.items():
                jobs.append((page, png, stem, name, tex_fmt, os.path.join(cache, '%s.%s.ktx' % (stem, name))))
        stale = [j for j in jobs if not (os.path.isfile(j[5]) and os.path.getmtime(j[5]) >= os.path.getmtime(j[1]))]
        if stale and texturec:
            print('[file_plan] ASTC: %d of %d page copies to encode with texturec (about 5 s each, ~%d s); the rest are '
                  'kept in %s' % (len(stale), len(jobs), len(stale) * 5, cache), flush=True)
        elif stale:
            print('[file_plan] ASTC: %d page copies are missing and there is no texturec: those pages are WebP only' % len(stale), flush=True)
        started, done = time.time(), 0
        for page, png, stem, name, tex_fmt, ktx in jobs:
                packed = ktx + 'z'
                fresh = os.path.isfile(ktx) and os.path.getmtime(ktx) >= os.path.getmtime(png)
                if not fresh and texturec:
                    os.makedirs(cache, exist_ok=True)
                    done += 1
                    print('[file_plan] ASTC %d/%d: %s as %s ...' % (done, len(stale), os.path.basename(png), tex_fmt), end='', flush=True)
                    t0 = time.time()
                    r = subprocess.run([texturec, '-f', png, '-o', ktx, '-t', tex_fmt, '-q', 'default'], capture_output=True, text=True)
                    if r.returncode != 0 or not os.path.isfile(ktx):
                        print(' failed', flush=True)
                        print('[file_plan] texturec failed on %s (%s): %s' % (png, tex_fmt, (r.stdout + r.stderr).strip()[-300:]), flush=True)
                        continue
                    left = (time.time() - started) / done * (len(stale) - done)
                    print(' %.1f s, %d KB (about %d s left)' % (time.time() - t0, os.path.getsize(ktx) // 1024, left), flush=True)
                    fresh = True
                if not fresh:
                    continue
                if not os.path.isfile(packed) or os.path.getmtime(packed) < os.path.getmtime(ktx):
                    raw = open(ktx, 'rb').read()
                    with open(packed, 'wb') as f:
                        f.write(ASTC_MAGIC + struct.pack('<Q', len(raw)) + zlib.compress(raw, 9))
                served = '%s/%s.%s.ktxz' % (os.path.dirname(page), stem, name)
                self.files[served] = packed
                out.setdefault(name, {})[page] = served
        return out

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
        variants = self.astc_copies({f for f in down if f in self.page_png}, astc_cache, texturec) if astc_cache else {}
        served = set(down) | {c for m in variants.values() for c in m.values()}
        files = {f: {'md5': md5_of(self.files[f]), 'bytes': os.path.getsize(self.files[f])} for f in sorted(served)}
        out = {'version': version, 'files': files, 'needs': needs}
        if variants:   # "variants": {"astc6x6": {"atlas/x.webp": "atlas/x.astc6x6.ktxz"}}: the page in that format
            out['variants'] = {k: dict(sorted(v.items())) for k, v in sorted(variants.items())}
        return out, sorted(core)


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
        copies = {c for m in lst.get('variants', {}).values() for c in m.values()}   # a page's other formats: one is used
        own = [f for f in lst['files'] if f not in copies]
        down = sum(lst['files'][f]['bytes'] for f in own)
        print('[file_plan] core: %d media files %s + data %s; downloaded when needed: %d files %s (the pages as WebP)' %
              (len(core), mb(core_bytes), mb(data_bytes), len(own), mb(down)))
        for k, v in lst['needs'].items():
            print('  %-24s %4d files %s' % (k, len(v), mb(sum(lst['files'][f]['bytes'] for f in v))))
        for name, m in sorted(lst.get('variants', {}).items()):
            webp = sum(lst['files'][pg]['bytes'] for pg in m)
            print('  pages as %-8s %3d pages %s (as WebP %s)' % (name, len(m), mb(sum(lst['files'][c]['bytes'] for c in m.values())), mb(webp)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
