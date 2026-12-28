"""make_gdd.py -- builds the game design wiki (docs/gdd/*.html; the owner, 2026-12-19: "make a GDD for what we got so far
with html ... make this as a wikipedia") from the game data, in Traditional Chinese and English (a switch on each page).

  python tools/gdd/make_gdd.py           write docs/gdd/ (pages, style.css, gdd.js, search.js, img/, data/)
  python tools/gdd/make_gdd.py --check   exit 1 when a page is not what the data gives now (test data.gdd_up_to_date)

The explanations are in gdd_pages_*.py; every table comes from assets/data. Pictures: the map sprites link to their source
files (art_raw/sprites). Opened from disk (file://): nothing is uploaded anywhere."""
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


class cWiki:
    """What the pages share: the data, links, icons and the monster pictures (made once, kept in m_mapFiles)."""

    def __init__(self, d):
        self.d = d
        with open(os.path.join(ROOT, 'assets', 'data', 'stage3d.json'), encoding='utf-8') as f:
            self.d3 = json.load(f)
        self.m_mapFiles = {}        # out-relative path -> bytes (the pictures made)
        self.m_vIndex = []          # the search list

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
