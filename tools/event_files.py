"""event_files.py -- the game's events for the Python tools: one JSON file each, in assets/data/events/<folder>/
(docs/gameplay/event_editor/09_STORY_LINES.md §4). The game's own reader is src/core/game/systems/story/event_files.h.

    folders()              categories.json's "folders", in order: [{"id", "name", "note"}]
    read()                 [(folder id, record)]: "title" / "desc" / "text" as text keys, as the game sees them
    words()                {text key: {language: text}}: the events' own words, to put beside text.json's strings
    write_folder(id, evs)  a generator's folder: each event written, the files of events that are gone removed
"""
import glob
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EVENTS = os.path.join(ROOT, 'assets', 'data', 'events')
FIELDS = ('title', 'desc', 'text')


def f_Load(l_strPath):
    with open(l_strPath, encoding='utf-8') as l_f:
        return json.load(l_f)


def folders():
    return f_Load(os.path.join(EVENTS, 'categories.json'))['folders']


def f_Files():
    for l_jF in folders():
        for l_strPath in sorted(glob.glob(os.path.join(EVENTS, l_jF['id'], '*.json'))):
            yield l_jF['id'], f_Load(l_strPath)


def read():
    l_vOut = []
    for l_strFolder, l_jE in f_Files():
        l_jRec = dict(l_jE)
        for l_strK in FIELDS:
            if not isinstance(l_jE.get(l_strK), str):
                l_jRec[l_strK] = '%s.%s' % (l_jE['eventId'], l_strK)
        l_vOut.append((l_strFolder, l_jRec))
    return l_vOut


def words():
    return {'%s.%s' % (l_jE['eventId'], l_strK): l_jE[l_strK] for _, l_jE in f_Files() for l_strK in FIELDS if isinstance(l_jE.get(l_strK), dict)}


def write_folder(l_strFolder, l_vEvents):
    if l_strFolder not in [l_jF['id'] for l_jF in folders()]:
        raise SystemExit('events/%s is not in categories.json "folders": the game would not read it' % l_strFolder)
    l_strDir = os.path.join(EVENTS, l_strFolder)
    os.makedirs(l_strDir, exist_ok=True)
    l_setKeep = set()
    for l_jE in l_vEvents:
        l_strPath = os.path.join(l_strDir, l_jE['eventId'] + '.json')
        l_setKeep.add(os.path.basename(l_strPath))
        l_jWas = f_Load(l_strPath) if os.path.exists(l_strPath) else {}
        l_jOut = {l_k: l_jE[l_k] for l_k in ('eventId', 'kind')}
        l_jOut['categories'] = l_jWas.get('categories', [])   # set by hand in the event editor: kept
        l_jOut.update({l_k: l_v for l_k, l_v in l_jE.items() if l_k not in l_jOut})
        with open(l_strPath, 'w', encoding='utf-8', newline='\n') as l_f:
            l_f.write(json.dumps(l_jOut, ensure_ascii=False, indent=2) + '\n')
    for l_strPath in glob.glob(os.path.join(l_strDir, '*.json')):
        if os.path.basename(l_strPath) not in l_setKeep:
            os.remove(l_strPath)
