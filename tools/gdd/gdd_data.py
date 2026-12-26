"""gdd_data.py -- the game data the GDD wiki is built from (tools/gdd/make_gdd.py): the JSON files, the text in both
languages, the floors and what stands on them, and the pictures (the sprites' source files; the monsters' battle art,
its two parts joined as its rig places them)."""
import glob
import json
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
DATA = os.path.join(ROOT, 'assets', 'data')
MEDIA = os.path.join(ROOT, 'assets', 'media')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import event_files  # noqa: E402
SPRITES = os.path.join(ROOT, 'art_raw', 'sprites')   # one file per map sprite (the source of game.atlas)


def f_Load(rel):
    with open(os.path.join(DATA, rel), encoding='utf-8') as f:
        return json.load(f)


class cData:
    def __init__(self):
        self.enemies = {k: v for k, v in f_Load('enemies.json').items() if isinstance(v, dict)}
        self.items = {k: v for k, v in f_Load('items.json').items() if isinstance(v, dict)}
        self.text = f_Load('text.json')['strings']
        self.text.update(event_files.words())   # the events' own words
        self.store = f_Load('store.json')
        self.battle = f_Load('battle.json')
        self.weapon_play = f_Load('weapon_play.json')
        self.special = f_Load('special_moves.json')
        self.moves = f_Load('moves.json')
        self.magic = f_Load('magic.json')
        self.stats = f_Load('stats.json')
        self.chests = f_Load('chests.json')
        self.upgrade = f_Load('weapon_upgrade.json')
        self.trial = f_Load('weapon_trial.json')
        self.behaviors = f_Load('monster_behaviors.json')
        self.skills = f_Load('skills.json')
        self.tower_run = f_Load('tower_run.json')
        self.story = f_Load('story.json')
        self.forge = f_Load('forge.json')
        self.missions = f_Load('missions.json')
        self.town = f_Load('town.json')
        self.town_people = f_Load('town_people.json')
        self.hub = f_Load('hub.json')
        self.dungeon = f_Load('dungeon.json')
        self.actors3d = f_Load('actors3d.json')
        self.events = self.f_LoadEvents()
        self.floors = self.f_LoadFloors()

    # ---- text ----
    def f_Tr(self, key_or_dict, fallback=''):
        """(en, zh) of a text key, or of a {"zh_TW", "en"} dict; the key itself when it is not text."""
        v = key_or_dict
        if isinstance(v, str):
            v = self.text.get(v, v if not fallback else fallback)
        if isinstance(v, dict):
            zh = v.get('zh_TW') or v.get('en') or ''
            en = v.get('en') or zh
            return en, zh
        return str(v), str(v)

    def f_Name(self, kind, id_):
        """A monster's or an item's name, (en, zh)."""
        if kind == 'monster':
            e = self.enemies.get(id_)
            return self.f_Tr(e['name']) if e and 'name' in e else (id_, id_)
        it = self.items.get(id_)
        if it and 'name' in it:
            return self.f_Tr(it['name'])
        return self.f_Tr('item.%s.name' % id_, id_)

    # ---- events ----
    def f_LoadEvents(self):
        self.event_folders = event_files.folders()
        return [dict(e, _pool=folder) for folder, e in event_files.read()]

    # ---- floors ----
    def f_LoadFloors(self):
        floors = []
        for path in sorted(glob.glob(os.path.join(DATA, 'story', 'floors', 'F*.stage.json'))):
            with open(path, encoding='utf-8') as f:
                d = json.load(f)
            legend = d.get('legend', {})
            counts = {}
            for row in d.get('tiles', []):
                for ch in row:
                    kind = legend.get(ch, '')
                    if ':' in kind:
                        cat, id_ = kind.split(':', 1)
                        counts.setdefault(cat, {}).setdefault(id_, 0)
                        counts[cat][id_] += 1
            links = {}
            for cell, o in d.get('objects', {}).items():
                if isinstance(o, dict) and o.get('events'):
                    links[cell] = o['events']
            floors.append({'id': d.get('id'), 'index': d.get('index', 0), 'name': d.get('name'), 'theme': d.get('theme', ''),
                           'size': (d.get('width', 0), d.get('height', 0)), 'things': counts, 'links': links,
                           'legend': legend, 'tiles': d.get('tiles', [])})
        floors.sort(key=lambda x: x['index'])
        return floors

    def f_MonsterFloors(self):
        """monster id -> [floor ids]"""
        out = {}
        for fl in self.floors:
            for id_ in fl['things'].get('monster', {}):
                out.setdefault(id_, []).append(fl['id'])
        return out

    def f_EventFloors(self):
        """event id -> [(floor id, what it is linked from)]: an event tile, or an object's "events" list."""
        out = {}
        for fl in self.floors:
            for id_ in fl['things'].get('event', {}):
                out.setdefault(id_, []).append((fl['id'], 'tile'))
            for cell, evs in fl['links'].items():
                x, y = (int(v) for v in cell.split(','))
                row = fl['tiles'][y] if y < len(fl['tiles']) else ''
                kind = fl['legend'].get(row[x], '') if x < len(row) else ''
                for e in evs:
                    out.setdefault(e, []).append((fl['id'], kind or cell))
        return out

    # ---- pictures ----
    @staticmethod
    def f_SpriteFile(name):
        """The map sprite's source file (art_raw/sprites/<name>.png), repo-relative; None when there is none."""
        if not name:
            return None
        name = name[:-4] if name.endswith('.png') else name
        rel = 'art_raw/sprites/%s.png' % name
        return rel if os.path.isfile(os.path.join(ROOT, rel)) else None

    def f_MonsterRigParts(self):
        """clip "idle_<x>" -> [(sprite "atlas:region", pos (x, y), pivot (px, py))] from assets/media/anim/monster_*.anim"""
        out = {}
        for path in glob.glob(os.path.join(MEDIA, 'anim', 'monster_*.anim')):
            with open(path, encoding='utf-8') as f:
                d = json.load(f)
            for c in d.get('clips', []):
                if not c.get('name', '').startswith('idle_') or c['name'] in out:
                    continue
                parts = []

                def walk(n, ox, oy):
                    pos = n.get('pos') or [0, 0, 0]
                    x, y = ox + pos[0], oy + pos[1]
                    if 'sprite' in n and ':' in n['sprite']:
                        parts.append((n['sprite'], (x, y), tuple(n.get('pivot', [0.5, 0.5])), n.get('order', 0)))
                    for ch in n.get('children', []):
                        walk(ch, x, y)
                walk(c['root'], 0, 0)
                if parts:
                    out[c['name'][5:]] = parts
        return out

    @staticmethod
    def f_AtlasRegions(atlas_name):
        """region -> (x, y, w, h) of assets/media/atlas/<atlas_name>.atlas (libGDX text form)"""
        regions, cur = {}, None
        with open(os.path.join(MEDIA, 'atlas', atlas_name + '.atlas'), encoding='utf-8') as f:
            for line in f:
                line = line.rstrip('\n')
                if line and not line.startswith(' ') and ':' not in line and not line.endswith('.png'):
                    cur = line.strip()
                m = re.match(r'\s+bounds:\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)', line)
                if m and cur:
                    regions[cur] = tuple(int(v) for v in m.groups())
        return regions

    def f_ArtKey(self, id_):
        """The battle-art clip a monster uses: its own idle_<id>, else its "look"'s; None: only its map sprite."""
        parts = self._parts if hasattr(self, '_parts') else self.f_MonsterRigParts()
        self._parts = parts
        if id_ in parts:
            return id_
        look = self.enemies.get(id_, {}).get('look')
        return look if look in parts else None
