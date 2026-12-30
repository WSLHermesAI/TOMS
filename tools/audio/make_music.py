#!/usr/bin/env python3
"""make_music.py -- makes a piece of game music with an AI model in the local ComfyUI (docs/engine/22_AUDIO_GENERATION.md).

    python tools/audio/make_music.py --name forest_battle --seconds 30 --bpm 140 --key "A minor" ^
        --tags "fantasy RPG battle music, instrumental, taiko drums, fast strings, wooden flute, energetic"

Writes Build/art_out/audio/music/<name>_<seed>.ogg (48 kHz stereo, 160 kbps). Nothing goes into the game until it is copied there.
By default the end is crossfaded into the start, so the track loops; --no-loop keeps it as made.
Change --seed for another take of the same words. Runs entirely on this PC.

It starts the ComfyUI of AIGamestyle/_comfyui if nothing answers at 127.0.0.1:8188, and stops it again afterwards.
--model: xl-sft (ACE-Step 1.5 XL SFT, the default: 50 steps, slower, better), stable3 (Stable Audio 3 Medium: instrumental only, up to
6 minutes; --bpm and --key are written into its words), ace-flash (ACE-Music-V1-Flash: the game's music since 2026-12-30; it needs a newer
ComfyUI, a second one: NEW_COMFY below) or turbo (the first ACE-Step 1.5). Their files: MODELS below.
"""
import argparse
import json
import os
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

import numpy as np

import ogg

ROOT = Path(__file__).resolve().parents[2]
COMFY = ROOT / 'AIGamestyle' / '_comfyui' / 'ComfyUI'
VENV_PY = COMFY / '.venv' / 'Scripts' / 'python.exe'
MODELS = {   # each file: the folder of ComfyUI's models it is in, its name
    'xl-sft': [('diffusion_models', 'acestep_v1.5_xl_sft_bf16.safetensors'), ('text_encoders', 'qwen_0.6b_ace15.safetensors'),
               ('text_encoders', 'qwen_1.7b_ace15.safetensors'), ('vae', 'ace_1.5_vae.safetensors')],
    'stable3': [('checkpoints', 'stable_audio_3_medium.safetensors'), ('text_encoders', 't5gemma_b_b_ul2.safetensors')],
    'ace-flash': [('checkpoints', 'ace_music_v1_flash_int8_convrot.safetensors')],
    'turbo': [('checkpoints', 'ace_step_1.5_turbo_aio.safetensors')],
}
SAVE_DB = -9   # the model's sound can go over full scale, and a FLAC cuts that flat (a harsh sound): it is saved this much quieter
SERVER = 'http://127.0.0.1:8188'
NEW_COMFY = Path(os.environ.get('TOMS_NEW_COMFY', 'D:/Work/AI/ComfyUI-d3d'))   # ComfyUI 0.50 or newer, at port 8190 (docs/engine/22 section 9)
OUT = ROOT / 'Build' / 'art_out' / 'audio' / 'music'
LOOP_FADE_S = 1.5
EXTRA_S = 6.0


def answering():
    try:
        urllib.request.urlopen(SERVER + '/system_stats', timeout=3).read()
        return True
    except OSError:
        return False


def use_new_comfy():
    """From now on the second, newer ComfyUI: it runs every model here, ace-flash only there."""
    global SERVER, COMFY, VENV_PY
    SERVER, COMFY, VENV_PY = 'http://127.0.0.1:8190', NEW_COMFY, NEW_COMFY / '.venv' / 'Scripts' / 'python.exe'
    if not VENV_PY.is_file():
        sys.exit(f'the newer ComfyUI is not in {NEW_COMFY}: see docs/engine/22_AUDIO_GENERATION.md section 9')


def start_server():
    print('starting ComfyUI (hidden) ...', flush=True)
    # --disable-all-custom-nodes: music needs none of the art add-ons, and they start slowly.
    log = open(ROOT / 'Build' / 'art_out' / 'audio' / 'comfyui.log', 'w', encoding='utf-8', errors='replace')
    process = subprocess.Popen([str(VENV_PY), 'main.py', '--disable-auto-launch', '--port', SERVER.rsplit(':', 1)[1], '--disable-all-custom-nodes'], cwd=COMFY, stdout=log, stderr=log,
                               creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    end = time.time() + 240
    while time.time() < end:
        if process.poll() is not None:
            sys.exit('ComfyUI stopped while starting: see Build/art_out/audio/comfyui.log')
        if answering():
            return process
        time.sleep(3)
    process.terminate()
    sys.exit('ComfyUI did not answer in 4 minutes: see Build/art_out/audio/comfyui.log')


def save_nodes(vae):
    return {
        '7': {'class_type': 'VAEDecodeAudio', 'inputs': {'samples': ['6', 0], 'vae': vae}},
        '9': {'class_type': 'AudioAdjustVolume', 'inputs': {'audio': ['7', 0], 'volume': SAVE_DB}},
    }


def graph(args, seed, seconds):
    """The official workflows (Comfy-Org workflow_templates: audio_ace_step1_5_xl_sft, audio_ace_step_1_5_checkpoint,
    audio_stable_audio_3_medium) with their settings."""
    start = getattr(args, 'start_from', '')   # a sound ComfyUI has as input: the piece is a variation of it (stable3)
    save = {'8': {'class_type': 'SaveAudio', 'inputs': {'audio': ['9', 0], 'filename_prefix': 'toms_music/' + args.name}}}
    if args.model == 'stable3':
        words = f'{args.tags}, {args.bpm} BPM, {args.key}'
        return {
            '1': {'class_type': 'CheckpointLoaderSimple', 'inputs': {'ckpt_name': MODELS['stable3'][0][1]}},
            '2': {'class_type': 'CLIPLoader', 'inputs': {'clip_name': MODELS['stable3'][1][1], 'type': 'stable_audio', 'device': 'default'}},
            '3': {'class_type': 'CLIPTextEncode', 'inputs': {'clip': ['2', 0], 'text': words}},
            '4': {'class_type': 'CLIPTextEncode', 'inputs': {'clip': ['2', 0], 'text': ''}},
            **({'12': {'class_type': 'LoadAudio', 'inputs': {'audio': start}},
                '5': {'class_type': 'VAEEncodeAudio', 'inputs': {'audio': ['12', 0], 'vae': ['1', 2]}}} if start else
               {'5': {'class_type': 'EmptyLatentAudio', 'inputs': {'seconds': seconds, 'batch_size': 1}}}),
            '6': {'class_type': 'KSampler', 'inputs': {
                'model': ['1', 0], 'positive': ['3', 0], 'negative': ['4', 0], 'latent_image': ['5', 0], 'seed': seed,
                'steps': args.steps or 8, 'cfg': 1.0, 'sampler_name': 'lcm', 'scheduler': 'simple', 'denoise': args.change if start else 1.0}},
            **save_nodes(['1', 2]), **save}
    if args.model == 'ace-flash':   # (audio_ace_music_flash): it writes a score first, then the music
        said = {'clip': ['1', 1], 'caption': f'{args.tags}, {args.bpm} BPM, 4/4, {args.key}. Instrumental game soundtrack, no lead vocals, no lyrics.', 'lyrics': '', 'duration': seconds, 'seed': seed}
        return {
            '1': {'class_type': 'CheckpointLoaderSimple', 'inputs': {'ckpt_name': MODELS['ace-flash'][0][1]}},
            '2': {'class_type': 'AceMusicFlashGenerateABC', 'inputs': {**said, 'max_abc_tokens': 8192, 'plan_mode': 'generate', 'plan_mode.plan_temperature': 1.0, 'plan_mode.plan_top_k': 30, 'plan_mode.plan_top_p': 0.9}},
            '3': {'class_type': 'TextEncodeAceMusicFlash', 'inputs': {**said, 'use_abc': False, 'plan_mode': 'use supplied plan', 'plan_mode.plan': ['2', 1], 'abc': ['2', 0]}},
            '4': {'class_type': 'ConditioningZeroOut', 'inputs': {'conditioning': ['3', 0]}},
            '5': {'class_type': 'EmptyAceMusicFlashLatentAudio', 'inputs': {'seconds': ['3', 1], 'batch_size': 1}},
            '6': {'class_type': 'KSampler', 'inputs': {
                'model': ['1', 0], 'positive': ['3', 0], 'negative': ['4', 0], 'latent_image': ['5', 0], 'seed': seed,
                'steps': args.steps or 15, 'cfg': 1.0, 'sampler_name': 'ab3', 'scheduler': 'simple', 'denoise': 1.0}},
            **save_nodes(['1', 2]), **save}
    if args.model == 'xl-sft':
        files = MODELS['xl-sft']
        load = {
            '1': {'class_type': 'UNETLoader', 'inputs': {'unet_name': files[0][1], 'weight_dtype': 'default'}},
            '10': {'class_type': 'DualCLIPLoader', 'inputs': {'clip_name1': files[1][1], 'clip_name2': files[2][1], 'type': 'ace', 'device': 'default'}},
            '11': {'class_type': 'VAELoader', 'inputs': {'vae_name': files[3][1]}},
        }
        clip, vae, steps, cfg = ['10', 0], ['11', 0], args.steps or 50, 7.0
    else:
        load = {'1': {'class_type': 'CheckpointLoaderSimple', 'inputs': {'ckpt_name': MODELS['turbo'][0][1]}}}
        clip, vae, steps, cfg = ['1', 1], ['1', 2], args.steps or 8, 1.0
    if args.cfg:
        cfg = args.cfg
    return {
        **load,
        '2': {'class_type': 'ModelSamplingAuraFlow', 'inputs': {'model': ['1', 0], 'shift': 3.0}},
        '3': {'class_type': 'TextEncodeAceStepAudio1.5', 'inputs': {
            'clip': clip, 'tags': args.tags, 'lyrics': args.lyrics, 'seed': seed, 'bpm': args.bpm, 'duration': seconds,
            'timesignature': args.beats, 'language': 'en', 'keyscale': args.key, 'generate_audio_codes': not args.no_audio_codes,
            'cfg_scale': 2.0, 'temperature': args.temperature, 'top_p': args.top_p, 'top_k': 0, 'min_p': 0.0}},
        '4': {'class_type': 'ConditioningZeroOut', 'inputs': {'conditioning': ['3', 0]}},
        '5': {'class_type': 'EmptyAceStep1.5LatentAudio', 'inputs': {'seconds': seconds, 'batch_size': 1}},
        '6': {'class_type': 'KSampler', 'inputs': {
            'model': ['2', 0], 'positive': ['3', 0], 'negative': ['4', 0], 'latent_image': ['5', 0], 'seed': seed,
            'steps': steps, 'cfg': cfg, 'sampler_name': 'euler', 'scheduler': 'simple', 'denoise': 1.0}},
        **save_nodes(vae), **save}


def run_graph(prompt):
    body = json.dumps({'prompt': prompt}).encode('utf-8')
    request = urllib.request.Request(SERVER + '/prompt', body, {'Content-Type': 'application/json'})
    try:
        prompt_id = json.load(urllib.request.urlopen(request, timeout=30))['prompt_id']
    except urllib.error.HTTPError as error:
        sys.exit('ComfyUI refused the workflow: ' + error.read().decode('utf-8', 'replace')[:800])
    started = time.time()
    while True:
        time.sleep(2)
        history = json.load(urllib.request.urlopen(f'{SERVER}/history/{prompt_id}', timeout=30))
        if prompt_id not in history:
            if time.time() - started > 1800:
                sys.exit('no result in 30 minutes')
            continue
        entry = history[prompt_id]
        if entry.get('status', {}).get('status_str') == 'error':
            sys.exit('ComfyUI failed: ' + json.dumps(entry['status'].get('messages', []))[:1200])
        print(f'generated in {time.time() - started:.0f} s', flush=True)
        return entry['outputs']['8']['audio'][0]


def fetch(info, path):
    query = urllib.parse.urlencode({'filename': info['filename'], 'subfolder': info.get('subfolder', ''), 'type': info.get('type', 'output')})
    path.write_bytes(urllib.request.urlopen(f'{SERVER}/view?{query}', timeout=120).read())


DECODE = r'''
import sys, av, numpy as np
c = av.open(sys.argv[1]); s = c.streams.audio[0]
r = av.AudioResampler(format='fltp', layout='stereo', rate=48000)
out = []
for frame in c.decode(s):
    for f in r.resample(frame):
        out.append(f.to_ndarray())
np.save(sys.argv[2], np.concatenate(out, axis=1).T)
'''


def decode(flac, npy):
    """To samples, with the av of ComfyUI's venv (this project's Python has no FLAC reader)."""
    subprocess.run([str(VENV_PY), '-c', DECODE, str(flac), str(npy)], check=True, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    return np.load(npy)


def trim_silence(samples, rate=48000, level=0.01):
    """The model often ends the song early and leaves silence after it: this cuts the quiet off both ends."""
    step = rate // 20
    loud = [i for i in range(0, len(samples) - step, step) if np.sqrt(np.mean(samples[i:i + step] ** 2)) >= level]
    if not loud:
        return samples
    return samples[loud[0]:loud[-1] + step]


def make_loop(samples, seconds, rate=48000):
    """The extra piece at the end fades out over the start as the start fades in (equal power), so the end meets the start."""
    fade = int(LOOP_FADE_S * rate)
    keep = min(int(seconds * rate), len(samples) - fade)
    t = np.linspace(0.0, np.pi / 2, fade)[:, None]
    out = samples[:keep].copy()
    out[:fade] = samples[:fade] * np.sin(t) + samples[keep:keep + fade] * np.cos(t)
    return out


def write_ogg(path, samples, rate=48000):
    peak = float(np.abs(samples).max()) or 1.0
    data = (samples / max(peak, 1.0) * 32767 * (0.95 if peak >= 0.95 else 1.0)).astype('<i2')
    ogg.pcm_to_ogg(path, data.tobytes(), rate, channels=2, quality=ogg.MUSIC_BITRATE)
    rms = float(np.sqrt(np.mean((data / 32768.0) ** 2)))
    print(f'{path}\n  {len(data) / rate:.1f} s, peak {np.abs(data).max() / 32768:.2f}, loudness (RMS) {rms:.3f}, {path.stat().st_size / 1e6:.2f} MB')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--tags', required=True, help='what it sounds like: style, instruments, mood. Add "instrumental" for no singing')
    p.add_argument('--name', default='music')
    p.add_argument('--seconds', type=float, default=30.0)
    p.add_argument('--bpm', type=int, default=120)
    p.add_argument('--key', default='A minor', help='e.g. "C major", "F# minor"')
    p.add_argument('--beats', default='4', choices=['2', '3', '4', '6'], help='beats in a bar')
    p.add_argument('--seed', type=int, default=1)
    p.add_argument('--model', default='xl-sft', choices=sorted(MODELS))
    p.add_argument('--steps', type=int, default=0, help='0: the model\'s own setting (xl-sft 50, stable3 and turbo 8)')
    p.add_argument('--cfg', type=float, default=0.0, help='how strictly it follows the words; 0: the model\'s own setting (xl-sft 7)')
    p.add_argument('--lyrics', default='[Instrumental]', help='words to sing, or [Instrumental]')
    p.add_argument('--no-loop', action='store_true')
    p.add_argument('--temperature', type=float, default=0.85)
    p.add_argument('--top-p', type=float, default=0.9)
    p.add_argument('--no-audio-codes', action='store_true', help='skip the step that plans the music first: faster, simpler music')
    args = p.parse_args()

    OUT.mkdir(parents=True, exist_ok=True)
    if args.model == 'ace-flash':
        use_new_comfy()
    made_server = None if answering() else start_server()
    try:
        for folder, name in MODELS[args.model]:   # (asked of ComfyUI: its models can be in several folders)
            if name not in json.load(urllib.request.urlopen(f'{SERVER}/models/{folder}', timeout=30)):
                sys.exit(f'ComfyUI has no {folder}/{name}: see docs/engine/22_AUDIO_GENERATION.md')
        seconds = args.seconds + (0.0 if args.no_loop else EXTRA_S)   # (extra: the model tends to end before the time it is given)
        info = run_graph(graph(args, args.seed, seconds))
        flac = OUT / f'_{args.name}_{args.seed}.flac'
        fetch(info, flac)
    finally:
        if made_server:
            made_server.terminate()
    npy = OUT / f'_{args.name}_{args.seed}.npy'
    samples = decode(flac, npy)
    if not np.isfinite(samples).all() or float(np.diff(samples, axis=0).std()) < 1e-4:   # (older ComfyUI reported success even then)
        sys.exit('the model made silence or bad numbers, not music: nothing written (docs/engine/22_AUDIO_GENERATION.md)')
    samples = trim_silence(samples)
    if not args.no_loop:
        samples = make_loop(samples, args.seconds)
        if len(samples) < int(args.seconds * 48000) - 48000:
            print(f'note: the model stopped early, so the loop is {len(samples) / 48000:.1f} s; try another --seed')
    write_ogg(OUT / f'{args.name}_{args.seed}.ogg', samples)
    flac.unlink(); npy.unlink()


if __name__ == '__main__':
    main()
