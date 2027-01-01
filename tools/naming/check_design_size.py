"""check_design_size.py -- no design resolution written in the code (the owner, 2027-01-01; docs/gameplay/12_UI_LAYOUT.md §2.1).

The canvas the game is laid out on follows the screen's shape, so a number written for it is wrong on another screen. Its
sizes stand in src/core/engine/canvas.h only; code asks toms::f_ScreenSize(renderer) (screen_size.h) for the size now,
toms::sCanvas{} for the default one, toms::g_oReplayCanvas for a replay's. It reports, outside comments:
- the canvas's sizes as numbers: 768, 1365, 1366, and the pairs 1024 x 768 and 1280 x 720 (or the other way round);
- a number in the place of a missing renderer: p ? p->f_Width() : 1024.0f;
- a variable named Design... given a number, and --design=<number> in a test's script.
Unit tests (*_test.cpp) may list screens to try.

    python tools/naming/check_design_size.py        exit 0: none; 1: the list

A number that is not the canvas (a window's first size, a texture) carries the comment  // size-ok
"""
import glob
import os
import re
import sys

from check_names import ROOT, f_StripComments

F = r'(?:\.0*)?f?'
RULES = [re.compile(r) for r in (
    r'(?<![\w.])(?:768|136[56])%s(?![\w.])' % F,
    r'(?<![\w.])1280%s\s*[,x]\s*(?:\w+\s*=\s*)?720(?![\d.]*\d)' % F, r'(?<![\w.])720%s\s*[,x]\s*(?:\w+\s*=\s*)?1280' % F,
    r'1024x768', r'f_(?:Width|Height)\(\)\s*:\s*\(?\d',
    r'Design\w*\s*=\s*[1-9]\d{2,}', r'--design=\d')]
SCRIPT = re.compile(r'--design=\d')


def main():
    bad = []
    files = [f for d in ('src', 'tools') for e in ('cpp', 'h') for f in glob.glob(os.path.join(ROOT, d, '**', '*.' + e), recursive=True)]
    for f in sorted(files):
        rel = os.path.relpath(f, ROOT).replace(os.sep, '/')
        if '/third_party/' in rel or rel.endswith('_test.cpp') or rel == 'src/core/engine/canvas.h':
            continue
        text = open(f, encoding='utf-8', errors='replace').read()
        raw = text.split('\n')
        for n, line in enumerate(f_StripComments(text).split('\n')):
            if any(r.search(line) for r in RULES) and 'size-ok' not in raw[n]:
                bad.append('%s:%d: %s' % (rel, n + 1, raw[n].strip()[:150]))
    tests = os.path.join(ROOT, 'tests')
    for f in sorted(glob.glob(os.path.join(tests, '**', '*.cmake'), recursive=True) + glob.glob(os.path.join(tests, '**', 'CMakeLists.txt'), recursive=True)):
        for n, line in enumerate(open(f, encoding='utf-8')):
            if SCRIPT.search(line.split('#')[0]) and 'size-ok' not in line:
                bad.append('%s:%d: %s' % (os.path.relpath(f, ROOT).replace(os.sep, '/'), n + 1, line.strip()[:150]))
    for b in bad:
        print(b)
    print('[check_design_size] %d design size(s) written in the code%s' % (len(bad), ': see docs/gameplay/12_UI_LAYOUT.md 2.1' if bad else ''))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
