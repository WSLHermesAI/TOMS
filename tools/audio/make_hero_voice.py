#!/usr/bin/env python3
"""make_hero_voice.py -- the hero's shouts with his attacks and ultimates (docs/gameplay/42_MODERN_BATTLE.md §9.3), from the local
speech model (ComfyLive, docs/engine/23): nothing is sent anywhere.

    python tools/audio/make_hero_voice.py            makes what is missing, and writes every shout into assets/media/sfx
    python tools/audio/make_hero_voice.py bow_1      only this one, spoken again
    python tools/audio/make_hero_voice.py --game     no speaking: only the game's files again from what was made

The words, the style and the seeds: hero_voice.json beside this file. Each is spoken once a seed (Build/art_out/voice/shouts); the louder and
fuller take goes into the game, unless its "take" names one: 0 the first seed, 1 the second. Its silence is cut and its level set.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

import ogg

ROOT = Path(__file__).resolve().parents[2]
VOICE = Path(__file__).with_name('hero_voice.json')
OUT = ROOT / 'Build' / 'art_out' / 'voice' / 'shouts'
GAME = ROOT / 'assets' / 'media' / 'sfx'
COMFY = ROOT / 'AIGamestyle' / 'ComfyLive' / 'build' / 'Release'
QUIET = {'creationflags': getattr(subprocess, 'CREATE_NO_WINDOW', 0)}
CUT = 'silenceremove=start_periods=1:start_threshold=-38dB:stop_periods=1:stop_duration=0.3:stop_threshold=-38dB'   # up to the first pause: what comes after it is only breath
LEVEL, PEAK = -18.0, -3.0   # dB: about where the game's other voices are


def take_path(name, k):
    return OUT / f'{name}_{"abcdef"[k]}.mp3'


def speak(name, spec, voice):
    for k, seed in enumerate(spec['seeds']):
        recipe = OUT / 'recipes' / f'{name}_{"abcdef"[k]}.json'
        recipe.parent.mkdir(parents=True, exist_ok=True)
        recipe.write_text(json.dumps({'graph': 'speech', 'text': spec['text'], 'language': voice['language'], 'speaker': voice['speaker'],
                                      'style': voice['styles'][spec['style']], 'seed': seed}), encoding='utf-8')
        subprocess.run([str(COMFY / 'ComfyLive.exe'), f'--make={recipe}', f'--out={take_path(name, k)}'], cwd=COMFY, capture_output=True, **QUIET)
        if not take_path(name, k).exists():
            sys.exit(f'{name}: the speech model made nothing (docs/engine/23)')


def measure(path, ffmpeg):
    """(mean dB, peak dB, seconds) of what is left once the silence is cut."""
    said = subprocess.run([ffmpeg, '-nostdin', '-hide_banner', '-i', str(path), '-af', CUT + ',volumedetect', '-f', 'null', '-'], capture_output=True, text=True, **QUIET).stderr
    n = max(map(int, re.findall(r'n_samples: (\d+)', said)))
    return float(re.search(r'mean_volume: ([-\d.]+)', said).group(1)), float(re.search(r'max_volume: ([-\d.]+)', said).group(1)), n / (ogg.sample_rate(path, ffmpeg) or 24000)


def to_game(name, spec, ffmpeg):
    takes = [take_path(name, k) for k in range(len(spec['seeds'])) if take_path(name, k).exists()]
    if not takes:
        sys.exit(f'{name}: nothing made yet')
    found = [measure(p, ffmpeg) for p in takes]
    least = 0.6 if len(spec['text'].split()) > 1 else 0.3   # shorter than this: a word was swallowed
    found = [(m, p, s) if s < 2.5 else (-99.0, p, s) for m, p, s in found]   # (it talked on)
    best = spec.get('take', max(range(len(takes)), key=lambda k: (found[k][2] >= least, found[k][0])))
    mean, peak, seconds = found[best]
    gain = LEVEL - mean
    limit = 10 ** (PEAK / 20)
    path = GAME / f'shout_{name}.ogg'
    subprocess.run([ffmpeg, '-nostdin', '-y', '-hide_banner', '-loglevel', 'error', '-i', str(takes[best]), '-af',
                    f'{CUT},volume={gain:.2f}dB,alimiter=limit={limit:.3f}:level=false,areverse,afade=d=0.03,areverse', '-ac', '1', '-c:a', 'libvorbis', *ogg.SFX_QUALITY, str(path)], check=True, **QUIET)
    print(f'{path.name:32} take {best}  {seconds:4.2f} s  {gain:+5.1f} dB')


def main():
    args = argparse.ArgumentParser()
    args.add_argument('names', nargs='*')
    args.add_argument('--game', action='store_true')
    args = args.parse_args()
    voice, ffmpeg = json.loads(VOICE.read_text(encoding='utf-8')), ogg.find_ffmpeg()
    for name, spec in voice['shouts'].items():
        if args.names and name not in args.names:
            continue
        if not args.game and (args.names or not take_path(name, 0).exists()):
            speak(name, spec, voice)
        to_game(name, spec, ffmpeg)


if __name__ == '__main__':
    main()
