#!/usr/bin/env python3
"""make_game_music.py -- makes the game's music from tools/audio/game_music.json, with even loudness and soft repeats
(docs/engine/22_AUDIO_GENERATION.md section 7).

    python tools/audio/make_game_music.py [names ...]     into Build/art_out/audio/game_music/, with a page to listen
    python tools/audio/make_game_music.py --to-game       and copies them into assets/media/music/

For each track: every seed is made once (kept as .npy: delete it to make it again), then
  - the repeat: the place where the music's end is most like its start, the beats on each other, and a fade of 4 s over it;
  - the join: when the two ends are not alike, Stable Audio 3 makes the seconds around it anew;
  - the loudness: slow jumps between its parts are evened out, all the way round the loop;
  - the best take is the one with the smallest jumps, the best repeat, the least high sound and, in a fight, the strongest beat. It is measured: listen before it goes in.
A boss's second part is a variation of the first with the same length and repeat, so the game can fade over at the same moment.
"""
import argparse
import hashlib
import html
import json
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import uuid
import wave
from pathlib import Path
from types import SimpleNamespace

import numpy as np

import make_music as mm
import ogg

OUT = mm.ROOT / 'Build' / 'art_out' / 'audio' / 'game_music'
GAME = mm.ROOT / 'assets' / 'media' / 'music'
EARLIER = [('The old music 最早的', 'music_before_20261226'), ('The soft one 柔和版', 'music_soft_20261226'), ('ACE-Step 1.5 and Stable Audio 3 前一版', 'music_before_ace_flash')]   # beside OUT, on the page
RATE = 48000
FADE_S = 4.0
LOUDNESS, PEAK_DB = -18.0, -1.5
GAME_FORMAT = ['-ar', '32000', '-c:a', 'libvorbis', '-q:a', '3']   # (the music has nothing above 16 kHz)
FPS = 25
HIGH_MOST = 2.5   # % of the sound over 2 kHz (a track's "high": its own)
BRIDGE_UNDER = 0.35   # the ends less alike than this: the join is made anew


def write_wav(path, samples):
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes((np.clip(samples, -1, 1) * 32767).astype('<i2').tobytes())


def upload(samples, name):
    """Gives ComfyUI a sound as input (its upload address is named for images; it takes any file)."""
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'a.wav'
        write_wav(path, samples)
        data = path.read_bytes()
    mark = uuid.uuid4().hex
    body = (f'--{mark}\r\nContent-Disposition: form-data; name="overwrite"\r\n\r\ntrue\r\n--{mark}\r\nContent-Disposition: form-data; name="image"; '
            f'filename="{name}.wav"\r\nContent-Type: audio/wav\r\n\r\n').encode() + data + f'\r\n--{mark}--\r\n'.encode()
    request = urllib.request.Request(mm.SERVER + '/upload/image', body, {'Content-Type': f'multipart/form-data; boundary={mark}'})
    return json.load(urllib.request.urlopen(request, timeout=60))['name']


def make_take(name, track, words, seed, start=None, change=1.0):
    asked = hashlib.md5(json.dumps([track['model'], track['bpm'], track['key'], track['seconds'], words, change]).encode()).hexdigest()[:8]
    kept = OUT / 'takes' / f'{name}_{seed}_{asked}.npy'   # (other words: another take)
    if kept.exists():
        return np.load(kept)
    print(f'{name}, take {seed}: ', end='', flush=True)
    args = SimpleNamespace(name=f'game_{name}', model=track['model'], tags=words, bpm=track['bpm'], key=track['key'], beats='4', steps=0, cfg=0.0,
                           lyrics='[Instrumental]', no_audio_codes=False, temperature=0.85, top_p=0.9, change=change,
                           start_from=upload(start, f'toms_{name}') if start is not None else '')
    flac = kept.with_suffix('.flac')
    mm.fetch(mm.run_graph(mm.graph(args, seed, float(track['seconds']))), flac)
    samples = mm.decode(flac, kept)
    flac.unlink()
    if not np.isfinite(samples).all() or float(np.diff(samples, axis=0).std()) < 1e-4:
        kept.unlink()
        sys.exit(f'{name}, take {seed}: the model made silence or bad numbers')
    return samples


def features(samples):
    """What is heard 25 times a second: 48 bands over the low and middle notes, as a direction (loudness left out)."""
    mono, step, size = samples.mean(1), RATE // FPS, 8192
    n = (len(mono) - size) // step
    frames = np.stack([mono[i * step:i * step + size] for i in range(n)]) * np.hanning(size)
    spectrum = np.abs(np.fft.rfft(frames))
    edges = np.unique(np.geomspace(8, 700, 49).astype(int))   # 47 Hz .. 4.1 kHz
    bands = np.log1p(30 * np.stack([spectrum[:, a:b].mean(1) for a, b in zip(edges, edges[1:])], 1))
    bands -= bands.mean(0)
    return bands / (np.linalg.norm(bands, axis=1, keepdims=True) + 1e-9)


def onsets(samples):
    """Where the beats are, 25 times a second: how much louder than just before (mean 0, spread 1)."""
    step = RATE // FPS
    power = np.log(np.sqrt((samples[:len(samples) // step * step] ** 2).mean(1).reshape(-1, step).mean(1)) + 1e-3)
    rise = np.maximum(0.0, np.diff(power, prepend=power[0]))
    return (rise - rise.mean()) / (rise.std() + 1e-9)


def find_loop(samples):
    """(start, length) in samples, and how alike the two ends are (1: the same). The start is in the first 8 s, the loop as long as it can be."""
    f = features(samples)
    beat = onsets(samples)[:len(f)]
    fade, n = int(FADE_S * FPS), len(f)
    best = (-9.0, 0, 0)
    for length in range(int(n * 0.76), n - fade):
        alike = np.cumsum(np.concatenate([[0.0], (f[:n - length] * f[length:]).sum(1)]))
        beats = np.cumsum(np.concatenate([[0.0], beat[:n - length] * beat[length:]]))
        for start in range(0, min(8 * FPS, n - length - fade) + 1):
            score = (alike[start + fade] - alike[start] + 0.4 * (beats[start + fade] - beats[start])) / fade
            if score + 0.4 * length / n > best[0]:
                best = (score + 0.4 * length / n, start, length)
    _, start, length = best
    start, length = start * RATE // FPS, length * RATE // FPS
    # to the sample: the shift (within 45 ms) where the two sounds lie best on each other, so the beats do too
    size, reach, mono = int(FADE_S * RATE), int(0.045 * RATE), samples.mean(1)
    reach = min(reach, start + length, len(mono) - size - start - length)
    if reach > 0:
        head = mono[start:start + size]
        tail = mono[start + length - reach:start + length + size + reach]
        m = 1 << (len(tail) + size).bit_length()
        together = np.fft.irfft(np.fft.rfft(tail, m) * np.conj(np.fft.rfft(head, m)), m)[:2 * reach + 1]
        length += int(together.argmax()) - reach
    a, b = best[1], best[2]
    return start, length, float((f[a:a + fade] * f[a + b:a + b + fade]).sum() / fade)


def close_loop(samples, start, length):
    size = min(int(FADE_S * RATE), len(samples) - start - length)
    head, tail = samples[start:start + size], samples[start + length:start + length + size]
    t = np.linspace(0.0, np.pi / 2, size)[:, None]
    same = float((head * tail).sum() / (np.sqrt((head ** 2).sum() * (tail ** 2).sum()) + 1e-9))   # alike sounds add up to more: taken back
    out = samples[start:start + length].copy()
    out[:size] = (head * np.sin(t) + tail * np.cos(t)) / np.sqrt(1.0 + 2.0 * max(0.0, same) * np.sin(t) * np.cos(t))
    return out


def around(loop, extra_s):
    """The loop and the first seconds of its next round."""
    return np.concatenate([loop, loop[:int(extra_s * RATE)]])


def bridge(name, track, words, seed, loop):
    """The join of the loop made anew: Stable Audio 3 gets the music with the join in its middle, and what it makes of it is used there only."""
    turned = np.roll(loop, -(len(loop) // 2), axis=0)
    other = make_take(name + '_bridge', {**track, 'model': 'stable3'}, words, seed, start=around(turned, 2), change=0.55)[:len(loop)]
    far = np.abs(np.arange(len(loop)) - (len(loop) - len(loop) // 2)) / RATE
    t = (np.clip((7.0 - far) / 3.0, 0, 1) * np.pi / 2)[:, None]   # all new to 4 s from the join, all old from 7 s
    return np.roll(turned * np.cos(t) + other * np.sin(t), len(loop) // 2, axis=0)


def loudness_line(samples, seconds, round_loop):
    """The loudness around each tenth of a second (a soft window, over the loop's end too)."""
    step = RATE // 10
    power = (samples[:len(samples) // step * step] ** 2).mean(1).reshape(-1, step).mean(1)
    x = np.arange(-int(seconds * 20), int(seconds * 20) + 1) / 10
    window = np.exp(-0.5 * (x / seconds) ** 2)
    wide = np.pad(power, len(x) // 2, mode='wrap' if round_loop else 'reflect')
    return np.sqrt(np.convolve(wide, window / window.sum(), 'valid')) + 1e-5


def even_out(samples):
    line = loudness_line(samples, 1.0, True)
    middle = np.sqrt((line ** 2).mean())
    gain = np.clip((middle / line) ** 0.85, 0.45, 3.0)
    at = (np.arange(len(samples)) / (RATE / 10) - 0.5)
    return samples * np.interp(at, np.arange(len(gain)), gain, period=len(gain))[:, None]


def biggest_step(samples):
    """dB between two seconds and the next two, the worst place, over the loop's end too."""
    db = 20 * np.log10(np.sqrt((samples[:len(samples) // RATE * RATE] ** 2).mean(1).reshape(-1, RATE).mean(1)) + 1e-6)
    return max(abs(np.roll(db, -i)[2:4].mean() - np.roll(db, -i)[:2].mean()) for i in range(len(db)))


def pulse(samples, bpm):
    """(how strong the beat is, 0..1; the beats a minute heard, nearest to those asked for): the hits compared with themselves one beat later."""
    step = RATE // 200
    power = np.sqrt((samples[:len(samples) // step * step] ** 2).mean(1).reshape(-1, step).mean(1))
    smooth = np.convolve(power, np.hanning(9) / np.hanning(9).sum(), 'same')
    hits = np.maximum(0.0, np.diff(np.log(smooth + 0.02 * smooth.max())))
    hits = hits - hits.mean()
    whole = (hits ** 2).sum()
    best = max(((float((hits[lag:] * hits[:-lag]).sum() / whole), 12000 / lag) for lag in range(int(12000 / (bpm * 1.08)), int(12000 / (bpm * 0.92)) + 1)))
    return best


def high_share(samples):
    spectrum = np.abs(np.fft.rfft(samples.mean(1))) ** 2
    return 100 * float(spectrum[np.fft.rfftfreq(len(samples), 1 / RATE) >= 2000].sum() / spectrum.sum())


def round_highs(samples, most=HIGH_MOST):
    """Turns down what is over about 2 kHz when it is more than this much of the sound (the owner found that shrill)."""
    much = high_share(samples)
    if much <= most:
        return samples
    less = np.sqrt(most / much)
    frequency = np.fft.rfftfreq(len(samples), 1 / RATE)
    slope = np.clip(np.log2(np.maximum(frequency, 1) / 1500), 0, 1)   # all of it from 3 kHz
    return np.fft.irfft(np.fft.rfft(samples, axis=0) * (1 + (less - 1) * slope)[:, None], len(samples), axis=0)


def loudness(path):
    said = subprocess.run([ogg.find_ffmpeg(), '-nostdin', '-hide_banner', '-nostats', '-i', str(path), '-af', 'ebur128', '-f', 'null', '-'], capture_output=True, text=True).stderr
    return float(said.rsplit('I:', 1)[1].split('LUFS')[0])


def notes(samples):
    """How strong each of the 12 notes is (C first), as a direction."""
    power = np.abs(np.fft.rfft(samples.mean(1) * np.hanning(len(samples)), 65536)) ** 2
    frequency = np.fft.rfftfreq(65536, 1 / RATE)
    low, out = (frequency > 60) & (frequency < 1500), np.zeros(12)
    np.add.at(out, (np.round(12 * np.log2(frequency[low] / 261.63)) % 12).astype(int), power[low])
    out = np.sqrt(out)
    return out / np.linalg.norm(out)


def last_chord(samples, first, last):
    """Ends a short piece on a strong beat between these seconds that sounds like its home chord, and lets that ring out: the model
    just stops at the length asked for."""
    major = np.array([6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88])
    heard = notes(samples)
    key = max(range(12), key=lambda i: np.corrcoef(np.roll(major, i), heard)[0, 1])
    home = np.zeros(12)
    home[[key, (key + 4) % 12, (key + 7) % 12]] = 1.2, 0.8, 0.9
    home /= np.linalg.norm(home)
    hits, step = onsets(samples), RATE // FPS
    beats = [i for i in range(int(first * FPS), min(len(hits), int(last * FPS))) if hits[i] > 1.0 and hits[i] == hits[max(0, i - 3):i + 4].max()]
    at = step * max(beats, key=lambda i: float(notes(samples[i * step:i * step + int(0.45 * RATE)]) @ home) + 0.05 * min(hits[i], 4) + 0.02 * i / FPS)
    ring = min(int(1.3 * RATE), len(samples) - at)
    out, size = samples[:at + ring].copy(), int(ring * 0.8)
    out[-size:] *= (np.cos(np.linspace(0, np.pi / 2, size)) ** 1.5)[:, None]
    out[at:] *= 1.12
    return out


def write_track(name, samples, high=HIGH_MOST):
    """At the game's one loudness; a rare drum hit over the top is rounded down, never cut flat."""
    samples = round_highs(samples, high)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'a.wav'
        write_wav(path, samples / np.abs(samples).max() * 0.9)
        samples = samples / np.abs(samples).max() * 0.9 * 10 ** ((LOUDNESS - loudness(path)) / 20)
        top, knee = 10 ** (PEAK_DB / 20), 0.6
        over = np.abs(samples) > knee
        samples = np.where(over, np.sign(samples) * (knee + (top - knee) * np.tanh((np.abs(samples) - knee) / (top - knee))), samples)
        write_wav(path, samples)
        why = subprocess.run([ogg.find_ffmpeg(), '-nostdin', '-y', '-v', 'error', '-i', str(path), *GAME_FORMAT, str(OUT / f'{name}.ogg')], capture_output=True, text=True).stderr
    if why:
        sys.exit(why)
    print(f'  {name}.ogg: {len(samples) / RATE:.1f} s, {(OUT / (name + ".ogg")).stat().st_size / 1e6:.2f} MB, {loudness(OUT / (name + ".ogg")):.1f} LUFS, biggest step {biggest_step(samples):.1f} dB, '
          f'over 2 kHz {high_share(samples):.1f} %, {100 * over.mean():.3f} % rounded', flush=True)


def make_track(name, track, style):
    words = track['words'] + ', ' + style
    takes = []
    for seed in track['seeds']:
        raw = make_take(name, track, words, seed)
        if 'chord' in track:   # a short piece that ends on its last chord
            done = last_chord(mm.trim_silence(raw), *track['chord'])
            takes.append((high_share(done), seed, raw, done, None))
            continue
        if 'ends' in track:   # a short piece: played once, its end fades away
            done = mm.trim_silence(raw)[:int(track['ends'] * RATE)].copy()
            size = int(1.8 * RATE)
            done[-size:] *= (np.cos(np.linspace(0, np.pi / 2, size)) ** 2)[:, None]
            takes.append((high_share(done), seed, raw, done, None))
            continue
        start, length, alike = find_loop(mm.trim_silence(raw))
        done = even_out(close_loop(mm.trim_silence(raw), start, length))
        score = biggest_step(done) - 8 * alike + 0.5 * high_share(done) - (20 * pulse(done, track['bpm'])[0] if track['style'] == 'battle' else 0.0)
        print(f'  take {seed}: {length / RATE:.1f} s from {start / RATE:.1f}, ends alike {alike:.2f}, biggest step {biggest_step(done):.1f} dB, over 2 kHz {high_share(done):.1f} %, beat {pulse(done, track["bpm"])[0]:.2f} at {pulse(done, track["bpm"])[1]:.0f}', flush=True)
        takes.append((score, seed, raw, done, alike))
    _, seed, raw, done, alike = min(takes, key=lambda take: take[0])
    print(f'{name}: take {seed}')
    if alike is not None and alike < BRIDGE_UNDER:
        done = even_out(bridge(name, track, words, seed, done))
    write_track(name, done, track.get('high', HIGH_MOST))
    if 'second' in track:
        second = track['second']
        other = make_take(second['name'], {**track, 'model': 'stable3'}, second['words'] + ', ' + style, seed, start=around(done, FADE_S + 1), change=second['change'])
        write_track(second['name'], even_out(close_loop(other, 0, len(done))))


def write_page(names):
    rows = ''
    for name in names:
        rows += f'<h2>{html.escape(name)}</h2>'
        for label, folder in EARLIER:
            if (OUT.parent / folder / f'{name}.ogg').exists():
                rows += f'<p>{label}<br><audio controls loop preload="none" src="../{folder}/{name}.ogg"></audio></p>'
        rows += f'<p><b>New 新</b><br><audio controls loop preload="none" src="{name}.ogg"></audio></p>'
    (OUT / 'index.html').write_text('<!DOCTYPE html><meta charset="utf-8"><title>The game\'s music</title><style>body{font:16px sans-serif;max-width:640px;margin:2em auto}audio{width:100%}</style>'
                                    '<h1>The game\'s music 遊戲音樂</h1><p>The oldest are louder: turn them down to compare. 最早的比較大聲，比較時請調低音量。</p>' + rows, encoding='utf-8')
    print(OUT / 'index.html')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('names', nargs='*')
    p.add_argument('--to-game', action='store_true')
    args = p.parse_args()
    data = json.loads(Path(__file__).with_name('game_music.json').read_text(encoding='utf-8'))
    unknown = [name for name in args.names if name not in data['tracks']]
    if unknown:
        sys.exit('not in game_music.json: ' + ', '.join(unknown))
    (OUT / 'takes').mkdir(parents=True, exist_ok=True)
    if any(track['model'] == 'ace-flash' for track in data['tracks'].values()):
        mm.use_new_comfy()
    server = None if mm.answering() else mm.start_server()
    made = []
    try:
        for name, track in data['tracks'].items():
            if args.names and name not in args.names:
                continue
            make_track(name, track, data['styles'][track['style']])
            made += [name] + ([track['second']['name']] if 'second' in track else [])
    finally:
        if server:
            server.terminate()
    if args.to_game:
        for name in made:
            shutil.copyfile(OUT / f'{name}.ogg', GAME / f'{name}.ogg')
    every = [n for name, track in data['tracks'].items() for n in [name] + ([track['second']['name']] if 'second' in track else [])]
    write_page([name for name in every if (OUT / f'{name}.ogg').exists()])


if __name__ == '__main__':
    main()
