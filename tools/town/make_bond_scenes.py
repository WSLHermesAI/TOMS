"""make_bond_scenes.py -- the villagers' affinity scenes and data (docs/gameplay/51_TOWN_BONDS.md §5).

Reads tools/town/bond_scenes_*.txt (the words) and writes, for each villager and each step (10, 30, 50, 70, 100),
assets/data/cinematics/bonds/<villager>_<step>.json (a scene the Cinematic Editor opens), and assets/data/town_bonds.json
(errands and rewards).

  python tools/town/make_bond_scenes.py                 the scenes that do not exist yet, and town_bonds.json
  python tools/town/make_bond_scenes.py --force [who]   all of them again (or one villager's): hand edits are lost

The text files, a line each, fields by "|":
  @who | spots | potion | material | rare thing | "stat amount" (at 100)
  e | job | zh | en                       an errand
  = | zh title | en title | guests        a scene (five of them)
  who | act | zh | en                     a line: L Leo, S the villager, or a guest's id; act: ACTS
  ? | zh | en | who | act | zh | en       an answer, and what is said to it
"""
import glob
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = os.path.join(ROOT, 'assets', 'data')
STEPS = [10, 30, 50, 70, 100]
ACTS = {'t': 'talk', 'n': 'nod', 's': 'sway', 'h': 'hop', 'l': 'look', 'f': 'scared', 'k': 'kneel', 'c': 'cheer', 'w': 'wave', 'a': 'cheer'}
HERO_ACTS = {'w': 'win', 'c': 'win', 'a': 'attack'}   # his other lines: he stands at ease
SIGNS = {'f': '!', 'l': '…', 'c': '♪', 'h': '♪'}
# where in the town (metres), each seen from the south with nothing before it; people / until as in town.json
SPOTS = {
    'castle': [22.5, 18.6], 'tower': [36, 13], 'shop': [12, 25], 'smith': [40.2, 25.8], 'square': [22.5, 29.9],
    'meadow': [21.5, 36.6], 'east_edge': [41, 31], 'training': [40.2, 25.8],
    'bakery': [-4.8, 13.6, 4], 'inn': [-10.4, 26.2, 4], 'clinic': [51.5, 13.6, 4], 'library': [47.2, 26.4, 4],
    'family': [9.5, 51.8, 10], 'mill': [29.6, 51.3, 10], 'weavers': [39.8, 50.8, 10], 'pond': [47.5, 45.6, 10]}
COLORS = ['#ffd98a', '#ffb3a1', '#b9e7a0', '#f2b8e6', '#a9e3e0', '#ffc27a', '#d5c4ff']


def text(zh, en):
    return {'zh_TW': zh, 'en': en}


def read():
    people, now = [], None
    for path in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'bond_scenes_*.txt'))):
        with open(path, encoding='utf-8') as f:
            for n, raw in enumerate(f, 1):
                p = raw.rstrip('\r\n').split('|')
                if not p[0]:
                    continue
                where = '%s:%d' % (os.path.basename(path), n)
                if p[0].startswith('@'):
                    now = {'who': p[0][1:], 'spots': p[1].split(','), 'things': p[2:5], 'stat': p[5].split(), 'errands': [], 'scenes': []}
                    people.append(now)
                elif p[0] == 'e':
                    now['errands'].append({'job': p[1], 'count': 1, 'desc': text(p[2], p[3])})
                elif p[0] == '=':
                    now['scenes'].append({'title': text(p[1], p[2]), 'guests': p[3].split(',') if len(p) > 3 else [], 'lines': [], 'where': where})
                elif p[0] == '?':
                    assert len(p) == 7, where
                    now['scenes'][-1]['lines'].append(p)
                else:
                    assert len(p) == 4 and p[1] in ACTS, where
                    now['scenes'][-1]['lines'].append(p)
    return people


def scene(person, step_at, sc, folk):
    who = person['who']
    names = {'S': who, 'L': 'leo'}
    cast = {'leo': {'actor': '@hero', 'at': 'far', 'face': who, 'height': 1.6, 'name': text('里歐', 'Leo'), 'color': '#9fd4ff'}}
    for i, k in enumerate([who] + sc['guests']):
        f = folk[k]
        cast[k] = {'actor': f['actor'], 'at': ['self', 'guest', 'guest2'][i], 'face': 'leo' if i == 0 else who,
                   'height': f.get('height', 1.6), 'name': f['name'], 'color': COLORS[(list(folk).index(k)) % len(COLORS)]}
    # they stand so that nobody hides another from the camera in the south
    marks = {'self': [0.7, 0, 0], 'leo_at': [-0.7, 0, 0.1], 'far': [-3.3, 0, 1.0], 'guest': [1.9, 0, -0.55], 'guest2': [-1.9, 0, -0.65]}
    if len(sc['guests']) == 0:
        marks = {k: v for k, v in marks.items() if not k.startswith('guest')}
    everybody = [who, 'leo'] + sc['guests']
    steps = []

    def say(ident, line, n, first=False):
        w, act, zh, en = line
        w = names.get(w, w)
        hero = w == 'leo'
        other = who if hero else 'leo'
        s = {'id': ident, 'end': 'press'}
        shots = [{'shot': 'two', 'of': [w, other]}, {'shot': 'close', 'of': [w], 'side': 1 if n % 2 else -1},
                 {'shot': 'shoulder', 'of': [w, other], 'side': 1 if n % 3 else -1}, {'shot': 'wide', 'of': everybody, 'turn': 12 if n % 2 else -12}]
        if w in sc['guests'] or (sc['guests'] and hero):   # (a guest behind the villager is in the way over the shoulder)
            shot = shots[1] if n % 2 else shots[3]
        elif act in 'kac':
            shot = shots[3]      # the whole body
        else:
            shot = shots[(n + step_at // 10) % 3]
        if not first:
            s['camera'] = [dict({'at': 0, 'cut': True}, **shot)]
        clip = HERO_ACTS.get(act) if hero else ACTS[act]
        acts = []
        if hero and act == 'a':
            acts.append({'at': 0, 'who': 'leo', 'do': 'show', 'part': 'weapon'})
        if clip:
            acts.append({'at': 100, 'who': w, 'do': 'clip', 'clip': clip})
        if act in SIGNS and (act != 'l' or n % 2):
            acts.append({'at': 150, 'who': w, 'do': 'sign', 'sign': SIGNS[act], 'ms': 1500})
        if hero and act == 'a':
            acts.append({'at': 1100, 'who': 'leo', 'do': 'hide', 'part': 'weapon'})
            s['sounds'] = [{'at': 250, 'sound': 'sfx.sword_slash', 'volume': 0.6}]
        # who has spoken goes back to standing; a kneeling one stays down for this line only
        for k in everybody:
            if k != w:
                acts.append({'at': 0, 'who': k, 'do': 'clip', 'clip': 'ease' if k == 'leo' else 'idle'})
        s['actors'] = acts
        s['words'] = [{'at': 250, 'who': w, 'text': text(zh, en)}]
        return s

    steps.append({'id': 'come', 'end': 'time', 'ms': 2300,
                  'camera': [{'at': 0, 'shot': 'wide', 'of': [who, 'leo_at'] + sc['guests'], 'cut': True, 'dist': 1.35, 'turn': -14},
                             {'at': 300, 'shot': 'wide', 'of': [who, 'leo_at'] + sc['guests'], 'ms': 2000, 'dist': 1.05}],
                  'actors': [{'at': 0, 'who': 'leo', 'do': 'hide', 'part': 'weapon'}, {'at': 100, 'who': 'leo', 'do': 'walk', 'to': 'leo_at'},
                             {'at': 2150, 'who': 'leo', 'do': 'face', 'to': who}, {'at': 2150, 'who': 'leo', 'do': 'clip', 'clip': 'ease'}],
                  'effects': [{'at': 0, 'do': 'fade', 'to': 1, 'ms': 0}, {'at': 60, 'do': 'fade', 'to': 0, 'ms': 600}]})
    lines, n = sc['lines'], 0
    i = 0
    while i < len(lines):
        if lines[i][0] != '?':
            s = say('line%d' % (n + 1), lines[i], n)
            steps.append(s)
            i += 1
            n += 1
            continue
        answers = []
        while i < len(lines) and lines[i][0] == '?':
            answers.append(lines[i])
            i += 1
        n += 1
        ask = steps[-1]           # the question stays on the screen, the answers under it
        ask['end'] = 'choice'
        ask['choices'] = [{'label': text(a[1], a[2]), 'next': 'answer%d' % (k + 1)} for k, a in enumerate(answers)]
        for k, a in enumerate(answers):
            s = say('answer%d' % (k + 1), a[3:], n + k)
            s['next'] = 'line%d' % (n + 1)
            steps.append(s)
    present = {'id': 'present', 'end': 'time', 'ms': 2600,
               'camera': [{'at': 0, 'shot': 'orbit', 'of': everybody, 'cut': True, 'deg': 14, 'ms': 2500, 'turn': -12}],
               'actors': [{'at': 0, 'who': who, 'do': 'clip', 'clip': 'cheer' if step_at >= 70 else 'nod'},
                          {'at': 250, 'who': who, 'do': 'sign', 'sign': '♥', 'ms': 2200}, {'at': 500, 'who': 'leo', 'do': 'clip', 'clip': 'win'}],
               'sounds': [{'at': 250, 'sound': 'sfx.battle_perfect' if step_at < 100 else 'sfx.battle_win', 'volume': 0.6}],
               'effects': [{'at': 300, 'fx': 'star_burst_big' if step_at == 100 else 'star_burst', 'on': who, 'scale': 0.6}, {'at': 2150, 'do': 'fade', 'to': 1, 'ms': 400}]}
    present['actors'] += [{'at': 300, 'who': g, 'do': 'clip', 'clip': 'cheer'} for g in sc['guests']]
    steps.append(present)
    out = {'id': '%s_%d' % (who, step_at), 'title': sc['title'], 'place': 'town',
           'spots': [dict({'at': SPOTS[s][:2]}, **({'people': SPOTS[s][2]} if len(SPOTS[s]) > 2 else {})) for s in person['spots']],
           'cast': cast, 'marks': marks, 'steps': steps}
    used = {'actors': set(), 'places': {'town'}, 'effects': set(), 'sounds': set(), 'music': set(), 'monsters': set()}
    for c in cast.values():
        if c['actor'] != '@hero':
            used['actors'].add(c['actor'])
    for s in steps:
        used['effects'] |= {e['fx'] for e in s.get('effects', []) if 'fx' in e}
        used['sounds'] |= {e['sound'] for e in s.get('sounds', [])}
    out['uses'] = {k: sorted(v) for k, v in used.items()}
    return out


def rewards(person):
    potion, material, rare = person['things']
    stat, amount = person['stat'][0], int(person['stat'][1])
    give = lambda item, count: {'type': 'give', 'itemId': item, 'count': count}
    gold = lambda n: {'type': 'addStat', 'stat': 'gold', 'delta': n}
    return [[give(potion, 2)], [give(material, 2)], [give(potion, 3), gold(80)], [give(rare, 1)], [give(rare, 1), {'type': 'addStat', 'stat': stat, 'delta': amount}]]


def dump(o, depth=0):
    """one step's cue a line, as the Cinematic Editor writes it"""
    pad = ' ' * depth
    if isinstance(o, dict) and depth < 3 and o:
        return '{\n' + ',\n'.join(pad + ' ' + json.dumps(k) + ': ' + dump(v, depth + 1) for k, v in o.items()) + '\n' + pad + '}'
    if isinstance(o, list) and o and isinstance(o[0], (dict, list)) and depth < 4:
        return '[\n' + ',\n'.join(pad + ' ' + dump(v, depth + 1) for v in o) + '\n' + pad + ']'
    return json.dumps(o, ensure_ascii=False)


def main():
    force = '--force' in sys.argv
    only = [a for a in sys.argv[1:] if not a.startswith('-')]
    with open(os.path.join(DATA, 'town_people.json'), encoding='utf-8') as f:
        folk = {p['id']: p for p in json.load(f)['people']}
    people = read()
    assert sorted(p['who'] for p in people) == sorted(folk), 'every villager once'
    folder = os.path.join(DATA, 'cinematics', 'bonds')
    os.makedirs(folder, exist_ok=True)
    written = 0
    for p in people:
        assert len(p['scenes']) == len(STEPS) and p['errands'], p['who']
        for at, sc in zip(STEPS, p['scenes']):
            path = os.path.join(folder, '%s_%d.json' % (p['who'], at))
            if os.path.exists(path) and not (force and (not only or p['who'] in only)):
                continue
            with open(path, 'w', encoding='utf-8', newline='\n') as f:
                f.write(dump(scene(p, at, sc, folk)) + '\n')
            written += 1
    out = {'_doc': [
        "town_bonds: the villagers' affinity (docs/gameplay/51_TOWN_BONDS.md). Made by tools/town/make_bond_scenes.py from tools/town/bond_scenes_*.txt.",
        'bondSteps: at each a scene (cinematics/bonds/<villager>_<step>.json) and a reward. errandPoints: an errand done; requestPoints: a request in the town (town_people.json); a quest on the board says its own ("friend", "affinity": town_work.json).',
        'people: errands: in turn, a job of the board done well "count" times. rewards: one a step, a dialogue\'s actions.'],
        'bondSteps': STEPS, 'errandPoints': 10, 'requestPoints': 10,
        'people': {p['who']: {'errands': p['errands'], 'rewards': rewards(p)} for p in people}}
    with open(os.path.join(DATA, 'town_bonds.json'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(dump(out) + '\n')
    print('%d villagers, %d scenes written' % (len(people), written))


if __name__ == '__main__':
    main()
