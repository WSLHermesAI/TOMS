"""make_gdd.py -- builds the game design wiki (docs/gdd/*.html; the owner, 2026-12-19: "make a GDD for what we got so far
with html ... make this as a wikipedia") from the game data, in Traditional Chinese and English (a switch on each page).

  python tools/gdd/make_gdd.py           write docs/gdd/ (pages, style.css, gdd.js, search.js, img/, data/)
  python tools/gdd/make_gdd.py --check   exit 1 when a page is not what the data gives now (test data.gdd_up_to_date)

The explanations are in gdd_pages_*.py; every table comes from assets/data. Pictures: the map sprites link to their source
files (art_raw/sprites); the monsters' battle art is joined from its atlas parts as its rig places them (img/monsters/,
with the monster's own tint). Opened from disk (file://): nothing is uploaded anywhere."""
import io
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from gdd_data import cData, ROOT, MEDIA                                   # noqa: E402
from gdd_html import PAGES, CSS, JS, page, esc, T                         # noqa: E402
import gdd_pages_play as P1                                               # noqa: E402
import gdd_pages_fight as P2                                              # noqa: E402
import gdd_pages_battle as P3                                             # noqa: E402
import gdd_pages_content as P4                                            # noqa: E402
import gdd_pages_make as P5                                               # noqa: E402
import gdd_pages_world as P6                                              # noqa: E402

OUT = os.path.join(ROOT, 'docs', 'gdd')
ART_H = 220   # the monsters' battle art, pixels high


class cWiki:
    """What the pages share: the data, links, icons and the monster pictures (made once, kept in m_mapFiles)."""

    def __init__(self, d):
        self.d = d
        with open(os.path.join(ROOT, 'assets', 'data', 'stage3d.json'), encoding='utf-8') as f:
            self.d3 = json.load(f)
        self.m_mapFiles = {}        # out-relative path -> bytes (the pictures made)
        self.m_mapArt = {}          # art key + tint -> out-relative path
        self.m_vIndex = []          # the search list
        self.m_mapParts = d.f_MonsterRigParts()
        self.m_mapAtlas = {}

    # ---- links and icons ----
    def f_Icon(self, sprite):
        f = self.d.f_SpriteFile(sprite)
        return '<img class="icon" src="../../%s" alt="">' % esc(f) if f else ''

    def f_ItemLink(self, id_):
        en, zh = self.d.f_Name('item', id_)
        return '<a href="items.html#i_%s">%s</a>' % (esc(id_), T(esc(en), esc(zh)))

    def f_MonLink(self, id_):
        en, zh = self.d.f_Name('monster', id_)
        return '<a href="monsters.html#m_%s">%s</a>' % (esc(id_), T(esc(en), esc(zh)))

    # ---- the monsters' battle art ----
    def f_Atlas(self, name):
        if name not in self.m_mapAtlas:
            from PIL import Image
            self.m_mapAtlas[name] = (Image.open(os.path.join(MEDIA, 'atlas', name + '.png')).convert('RGBA'), self.d.f_AtlasRegions(name))
        return self.m_mapAtlas[name]

    def f_ArtFile(self, key, tint=None):
        """img/monsters/<key>[_<tint>].webp: the rig's parts joined (body, then head over it), tinted; None without parts."""
        if key not in self.m_mapParts:
            return None
        tag = key + ('' if not tint else '_' + '_'.join('%d' % round(100 * c) for c in tint))
        if tag in self.m_mapArt:
            return self.m_mapArt[tag]
        from PIL import Image
        parts = []
        for spr, (x, y), (px, py), order in self.m_mapParts[key]:
            atlas, region = spr.split(':', 1)
            if not atlas.startswith('monster_'):
                continue   # (a map sprite in a rig: the page shows the sprite itself)
            page_img, regions = self.f_Atlas(atlas)
            if region not in regions:
                continue
            rx, ry, rw, rh = regions[region]
            parts.append((order, page_img.crop((rx, ry, rx + rw, ry + rh)), x - px * rw, y - py * rh))
        if not parts:
            return None
        x0 = min(p[2] for p in parts)
        y0 = min(p[3] for p in parts)
        x1 = max(p[2] + p[1].width for p in parts)
        y1 = max(p[3] + p[1].height for p in parts)
        canvas = Image.new('RGBA', (int(x1 - x0) + 1, int(y1 - y0) + 1), (0, 0, 0, 0))
        for order, im, x, y in sorted(parts, key=lambda q: q[0]):
            canvas.alpha_composite(im, (int(round(x - x0)), int(round(y - y0))))
        if tint:
            r, g, b_, a = canvas.split()
            t = list(tint) + [1.0] * (4 - len(tint))
            r = r.point(lambda v: int(v * t[0]))
            g = g.point(lambda v: int(v * t[1]))
            b_ = b_.point(lambda v: int(v * t[2]))
            a = a.point(lambda v: int(v * t[3]))
            canvas = Image.merge('RGBA', (r, g, b_, a))
        canvas.thumbnail((ART_H * 3, ART_H), Image.LANCZOS)
        buf = io.BytesIO()
        canvas.save(buf, 'WEBP', quality=82, method=6)
        rel = 'img/monsters/%s.webp' % tag
        self.m_mapFiles[rel] = buf.getvalue()
        self.m_mapArt[tag] = rel
        return rel

    def f_MonsterArt(self, id_):
        key = self.d.f_ArtKey(id_)
        return self.f_ArtFile(key, self.d.enemies.get(id_, {}).get('tint')) if key else None

    # ---- the search list ----
    def f_AddIndex(self, href, en, zh, page_title):
        self.m_vIndex.append({'href': href, 'en': en, 'zh': zh, 'page': page_title})

    def f_BuildIndex(self, tocs):
        for (file, en, zh, _, _z), toc in zip(PAGES, tocs):
            self.f_AddIndex(file, en, zh, en)
            for id_, ten, tzh in toc:
                self.f_AddIndex('%s#%s' % (file, id_), ten, tzh, en)
        d = self.d
        for k in d.enemies:
            en, zh = d.f_Name('monster', k)
            self.f_AddIndex('monsters.html#m_' + k, en, zh, 'Monsters')
        for k, it in d.items.items():
            en, zh = d.f_Name('item', k)
            self.f_AddIndex(('weapons.html#' if it.get('type') == 'weapon' else 'items.html#i_') + k, en, zh,
                            'Weapons' if it.get('type') == 'weapon' else 'Items')
        for e in d.events:
            en, zh = d.f_Tr(e.get('title', e['eventId']))
            self.f_AddIndex('events.html#p_' + e['_pool'], '%s (%s)' % (en, e['eventId']), '%s（%s）' % (zh, e['eventId']), 'Events')
        for k, s in d.magic.get('spells', {}).items():
            en, zh = d.f_Tr(s.get('name', k))
            self.f_AddIndex('magic.html#spells', en, zh, 'Magic')


BUILDERS = {'index.html': P1.f_Index, 'story.html': P1.f_Story, 'tower.html': P2.f_Tower,
            'dungeon.html': P6.f_Dungeon, 'town.html': P6.f_Town, 'battle.html': P3.f_Battle,
            'damage.html': P3.f_Damage, 'hero.html': P3.f_Hero, 'weapons.html': P4.f_Weapons, 'magic.html': P4.f_Magic,
            'monsters.html': P4.f_Monsters, 'items.html': P4.f_Items, 'events.html': P4.f_Events, 'art.html': P5.f_Art,
            'tools.html': P5.f_Tools}


def f_Build():
    """out-relative path -> bytes, every file of the wiki."""
    d = cData()
    w = cWiki(d)
    bodies, tocs = {}, []
    for file, *_ in PAGES:
        body, toc = BUILDERS[file](d, w)
        bodies[file] = (body, toc)
        tocs.append(toc)
    w.f_BuildIndex(tocs)
    files = dict(w.m_mapFiles)
    for file, (body, toc) in bodies.items():
        files[file] = page(file, body, toc, '').encode('utf-8')
    files['style.css'] = CSS.encode('utf-8')
    files['gdd.js'] = JS.encode('utf-8')
    files['search.js'] = ('// the search list (make_gdd.py)\nconst GDD_INDEX = %s;\n' % json.dumps(w.m_vIndex, ensure_ascii=False, indent=0)).encode('utf-8')
    files['data/damage_examples.json'] = (json.dumps({'_comment': 'The damage page\'s worked examples (tools/gdd/make_gdd.py); '
                                                      'unit.damage_formula_test checks them against the game\'s code.',
                                                      'examples': P3.f_DamageExamples(d)}, ensure_ascii=False, indent=1) + '\n').encode('utf-8')
    return files


def main():
    check = '--check' in sys.argv
    files = f_Build()
    stale = []
    for rel, data in sorted(files.items()):
        path = os.path.join(OUT, rel)
        old = open(path, 'rb').read() if os.path.isfile(path) else None
        if rel.endswith('.webp'):
            same = old is not None   # (an encoder may differ by a byte; the picture's name is what matters)
        else:
            same = old == data
        if same:
            continue
        stale.append(rel)
        if not check:
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as f:
                f.write(data)
    if check:
        if stale:
            print('[gdd] %d file(s) not up to date: %s -- run python tools/gdd/make_gdd.py' % (len(stale), ', '.join(stale[:10])))
            return 1
        print('[gdd] up to date (%d files)' % len(files))
        return 0
    print('[gdd] %d of %d file(s) written to %s' % (len(stale), len(files), OUT))
    return 0


if __name__ == '__main__':
    sys.exit(main())
