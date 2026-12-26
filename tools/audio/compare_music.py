#!/usr/bin/env python3
"""compare_music.py -- the same pieces made by each music model, at one loudness, on a page to listen to them side by side.

    python tools/audio/compare_music.py [--models turbo,xl-sft,stable3] [--page-only]

Writes Build/art_out/audio/compare/ (open index.html). Nothing goes into the game. A piece already made is kept: delete its file to
make it again. The words are gentle on purpose: low, soft instruments, nothing bright (docs/engine/22_AUDIO_GENERATION.md §7).
"""
import argparse
import html
import subprocess
import sys
from pathlib import Path

import ogg

ROOT = Path(__file__).resolve().parents[2]
MADE = ROOT / 'Build' / 'art_out' / 'audio' / 'music'
OUT = ROOT / 'Build' / 'art_out' / 'audio' / 'compare'
SOFT = 'warm mellow tone, soft low-passed highs, natural acoustic instruments, instrumental, steady, no intro, no ending'
PIECES = {   # the game's track it would replace: beats a minute, key, words
    'battle_village': (112, 'D minor', 'folk fantasy battle music, cello and viola ostinato, nylon guitar, low wooden flute melody, soft frame drum, upright bass, ' + SOFT),
    'battle_normal': (120, 'A minor', 'orchestral fantasy battle music, low strings ostinato, french horns, soft timpani and taiko, bassoon, warm cello melody, ' + SOFT),
    'boss_chapter': (104, 'C minor', 'dark orchestral boss battle music, deep cellos and double basses, trombones, large soft drums, low male choir hum, tense, ' + SOFT),
}
NAMES = {'game': 'In the game today', 'turbo': 'ACE-Step 1.5 Turbo (old model, new gentle words)', 'xl-sft': 'ACE-Step 1.5 XL SFT', 'stable3': 'Stable Audio 3 Medium'}


def level(source, target):
    """One loudness for all, so the louder one does not seem the better one."""
    why = subprocess.run([ogg.find_ffmpeg(), '-nostdin', '-y', '-v', 'error', '-i', str(source), '-af', 'loudnorm=I=-18:TP=-2:LRA=11', '-ar', '48000',
                          '-c:a', 'libvorbis', '-q:a', '6', str(target)], capture_output=True, text=True).stderr
    if why:
        sys.exit(why)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--models', default='turbo,xl-sft,stable3')
    p.add_argument('--seconds', type=int, default=45)
    p.add_argument('--seed', type=int, default=11)
    p.add_argument('--page-only', action='store_true')
    args = p.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    for piece, (bpm, key, words) in PIECES.items():
        level(ROOT / 'assets' / 'media' / 'music' / f'{piece}.ogg', OUT / f'{piece}_game.ogg')
        for model in [] if args.page_only else args.models.split(','):
            target = OUT / f'{piece}_{model}.ogg'
            if target.exists():
                continue
            name = f'cmp_{piece}_{model}'
            subprocess.run([sys.executable, str(Path(__file__).with_name('make_music.py')), '--model', model, '--name', name, '--tags', words, '--bpm', str(bpm),
                            '--key', key, '--seconds', str(args.seconds), '--seed', str(args.seed)], check=True)
            level(MADE / f'{name}_{args.seed}.ogg', target)
    rows = ''.join('<h2>%s</h2>' % html.escape(piece) + ''.join(
        f'<p>{html.escape(NAMES[m])}<br><audio controls loop preload="none" src="{piece}_{m}.ogg"></audio></p>' for m in NAMES if (OUT / f'{piece}_{m}.ogg').exists()) for piece in PIECES)
    (OUT / 'index.html').write_text('<!DOCTYPE html><meta charset="utf-8"><title>Music models compared</title><style>body{font:16px sans-serif;max-width:640px;margin:2em auto}'
                                    'audio{width:100%}</style><h1>Music models compared</h1><p>All at the same loudness. 音量都相同。</p>' + rows, encoding='utf-8')
    print(OUT / 'index.html')


if __name__ == '__main__':
    main()
