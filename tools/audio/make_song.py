#!/usr/bin/env python3
"""make_song.py -- makes the game's song, with its singer, from tools/audio/song.json (docs/engine/22_AUDIO_GENERATION.md section 10).

    python tools/audio/make_song.py [--voice girl] [--seed 11]     each voice and seed into Build/art_out/audio/song/, with a page to listen
    python tools/audio/make_song.py --to-game girl_11              copies that one into assets/media/music/theme_song.ogg

It uses the ComfyUI at port 8188 when that one runs and has the model, else it starts the second one (make_music.py). Runs entirely on this PC.
"""
import argparse
import html
import json
import shutil
import subprocess
import sys
import tempfile
import urllib.request
from pathlib import Path
from types import SimpleNamespace

import numpy as np

import make_game_music as mg
import make_music as mm
import ogg

OUT = mm.ROOT / 'Build' / 'art_out' / 'audio' / 'song'
FORMAT = ['-ar', '44100', '-c:a', 'libvorbis', '-q:a', '4']   # (a singer needs the highs the game's other music has not)


def has_model():
    try:
        said = urllib.request.urlopen(mm.SERVER + '/object_info/CheckpointLoaderSimple', timeout=10).read().decode()
    except OSError:
        return False
    return mm.MODELS['ace-flash'][0][1] in said


def song_graph(song, voice, seed):
    args = SimpleNamespace(name='song', model='ace-flash', tags='', bpm=song['bpm'], key=song['key'], steps=0)
    graph = mm.graph(args, seed, float(song['seconds']))
    said = {'caption': f"{song['voices'][voice]}, {song['words']}, {song['bpm']} BPM, 4/4, {song['key']}, lyrics in Mandarin Chinese", 'lyrics': '\n'.join(song['lyrics'])}
    for node in ('2', '3'):
        graph[node]['inputs'].update(said)
    return graph


def finish(samples, path):
    """The silence round it cut, a soft end, the loudness of the game's music, no peak cut flat."""
    samples = mm.trim_silence(samples)
    size = int(1.5 * mg.RATE)
    samples[-size:] *= (np.cos(np.linspace(0, np.pi / 2, size)) ** 2)[:, None]
    with tempfile.TemporaryDirectory() as folder:
        wav = Path(folder) / 'a.wav'
        level = samples / np.abs(samples).max() * 0.9
        mg.write_wav(wav, level)
        level = level * 10 ** ((mg.LOUDNESS - mg.loudness(wav)) / 20)
        top, knee = 10 ** (mg.PEAK_DB / 20), 0.6
        level = np.where(np.abs(level) > knee, np.sign(level) * (knee + (top - knee) * np.tanh((np.abs(level) - knee) / (top - knee))), level)
        mg.write_wav(wav, level)
        subprocess.run([ogg.find_ffmpeg(), '-nostdin', '-y', '-v', 'error', '-i', str(wav), *FORMAT, str(path)], check=True)
    print(f'{path.name}: {len(level) / mg.RATE:.1f} s, {path.stat().st_size / 1e6:.2f} MB, {mg.loudness(path):.1f} LUFS, over 2 kHz {mg.high_share(level):.1f} %', flush=True)


def write_page(song):
    rows = ''.join(f'<h2>{p.stem}</h2><audio controls preload="none" src="{p.name}"></audio>' for p in sorted(OUT.glob('*.ogg')))
    (OUT / 'index.html').write_text('<!DOCTYPE html><meta charset="utf-8"><title>The game\'s song</title><style>body{font:16px sans-serif;max-width:640px;margin:2em auto}audio{width:100%}</style>'
                                    f"<h1>{html.escape(song['title']['zh_TW'])} {html.escape(song['title']['en'])}</h1>{rows}<pre>{html.escape(chr(10).join(song['lyrics']))}</pre>", encoding='utf-8')
    print(OUT / 'index.html')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--voice')
    p.add_argument('--seed', type=int)
    p.add_argument('--to-game', metavar='VOICE_SEED')
    args = p.parse_args()
    song = json.loads(Path(__file__).with_name('song.json').read_text(encoding='utf-8'))
    if args.to_game:
        shutil.copyfile(OUT / f'{args.to_game}.ogg', mg.GAME / f"{song['name']}.ogg")
        return
    if args.voice and args.voice not in song['voices']:
        sys.exit('voices: ' + ', '.join(song['voices']))
    OUT.mkdir(parents=True, exist_ok=True)
    server = None
    if not has_model():
        mm.use_new_comfy()
        server = None if mm.answering() else mm.start_server()
    try:
        for seed in [args.seed] if args.seed is not None else song['seeds']:
            for voice in [args.voice] if args.voice else song['voices']:
                name = f'{voice}_{seed}'
                kept = OUT / f'{name}.npy'   # (other words: delete it)
                if not kept.exists():
                    flac = OUT / f'{name}.flac'
                    mm.fetch(mm.run_graph(song_graph(song, voice, seed)), flac)
                    mm.decode(flac, kept)
                    flac.unlink()
                finish(np.load(kept).copy(), OUT / f'{name}.ogg')
    finally:
        if server:
            server.terminate()
    write_page(song)


if __name__ == '__main__':
    main()
