# 22. Making Music and Sound Effects

中文：[zh_TW/22_AUDIO_GENERATION.md](zh_TW/22_AUDIO_GENERATION.md).

**All the game's sound and music is OGG Vorbis** (the owner, 2026-11-07). Two local tools make audio for the game. Neither uploads anything, and neither changes the game: the files go to `Build/art_out/audio/` until someone copies them in.

Speech (a person saying given sentences) and AI-made sound effects (animals, backgrounds, metal) are in
[23_SPEECH_AND_SOUND_EFFECTS.md](23_SPEECH_AND_SOUND_EFFECTS.md).

| | Music | Sound effects |
|---|---|---|
| Tool | `tools/audio/make_music.py` | `tools/audio/make_sfx.py` |
| How | ACE-Step 1.5, an AI model, in the local ComfyUI | Plain maths from short recipes, no AI |
| Time | About 40 s for 30 to 60 s, including starting ComfyUI | Under a second |
| Output | 48 kHz stereo OGG, 160 kbps (about 0.5 MB for 26 s) | 44.1 kHz mono OGG, quality 5, the same as `assets/media/sfx/` |

## 1. Make music

```
python tools/audio/make_music.py --name forest_battle --seconds 30 --bpm 140 --seed 2 --tags "fantasy RPG battle music, instrumental, full orchestra from the first second, taiko drums, fast strings, wooden flute, bright, energetic, constant intensity, no intro, no ending, game loop"
```

This writes `Build/art_out/audio/music/forest_battle_2.ogg`. The script starts ComfyUI hidden and stops it afterwards, if it is not running already.

| Option | Meaning |
|---|---|
| `--tags` | What it should sound like: style, instruments, mood |
| `--seconds` | The length you want; the model may stop a little sooner |
| `--bpm`, `--key`, `--beats` | Tempo, key such as `"F# minor"`, beats in a bar |
| `--seed` | Another take of the same words. Try several and keep the best |
| `--name` | The file's name |
| `--no-loop` | Keep the piece as made, with no crossfade from the end into the start |
| `--lyrics` | Words to sing; the default is `[Instrumental]` |

**Getting a good loop.** Without help the model writes a song, with a quiet intro and an ending. Say `constant intensity, no intro, no ending, game loop` in the tags. The script cuts silence from both ends and crossfades the end into the start over 1.5 s. Listen to the loop point: the crossfade removes a click, but it cannot make two different musical moments match.

## 2. Make sound effects

```
python tools/audio/make_sfx.py --list
python tools/audio/make_sfx.py hit_heavy coin
python tools/audio/make_sfx.py --all
```

This writes `Build/art_out/audio/sfx/<name>.ogg`. The recipes are `sword_slash`, `bow_release`, `hit_heavy`, `dodge`, `danger_warning`, `coin`, `ui_click` and `level_up`.

A new sound is a new entry in `tools/audio/sfx_recipes.json`, a list of layers played together:

```json
"my_zap": [
  { "wave": "saw", "ms": 200, "curve": 2, "gain": 0.6, "pitch": [1800, 200], "low": [6000, 1200] },
  { "wave": "noise", "ms": 80, "curve": 3, "gain": 0.3, "high": 2000 }
]
```

| Field | Meaning |
|---|---|
| `wave` | `noise` (hiss, impacts, whooshes), `sine` (soft), `square` (retro), `saw` (buzzy) |
| `ms`, `at` | How long it lasts; when it starts |
| `gain` | How loud this layer is against the others |
| `attack`, `curve` | Milliseconds to full volume; how fast it fades (1 even, higher faster) |
| `pitch` | `[from, to]` in Hz: falling sounds heavy, rising sounds bright |
| `low`, `high` | Keep what is below or above this Hz; `low` may be `[from, to]`, which makes a whoosh |

`--seed` gives another variation of a sound with noise in it.

## 3. Put one in the game

1. Listen to it.
2. Copy the OGG to `assets/media/sfx/` (`make_sfx.py <name> --to-game` writes it there at the game's level) or `assets/media/music/`.
3. For a new file, add its key to `assets/media/resources.json`, such as `"sfx.coin": { "type": "file", "path": "sfx/coin.ogg" }`, and run `python tools/make_res_keys.py`.
4. Name it by its key: in data, `"sound": "sfx.coin"`; in code, `m_oAudio.f_Play(toms::key::g_pszSfxCoin)`. No file name goes in code ([12_RESOURCE_MANAGER.md](12_RESOURCE_MANAGER.md) §4.3b).

Everything plays through the `Audio` engine, so it stays muted in the background.

**The game's music** (the owner, 2026-11-14): five looping tracks, all set in `battle.json` `music`:

| Track | Key | Loop | Plays |
|---|---|---|---|
| Walking on a stage: light, nervous | `music.stage_walk` | 75 s | `"stage"`: on a stage with no battle (`"stageVolume"`, `"stageFadeInMs"`); battles and the title replace it |
| A normal battle | `music.battle_normal` | 31 s | `"normal"`, or a floor range's own (`backdrops` `"music"`) |
| A small boss | `music.boss_mini` | 52 s | `"boss"` `"mini"`: `enemies.json` `"bossTier": "mini"` (the stone golem, the tutorial toad) |
| A stage boss | `music.boss_stage` | 54 s | `"boss"` `"stage"`: the F01-F10 stair guards |
| The final boss | `music.boss_final` | 56 s | `"boss"` `"final"`: Vorkath |

A battle takes the highest boss tier among its monsters, else the floor's track, else `"normal"`. `Audio::f_PlayMusic(key, volume, fadeInMs)` loops it and fades it over the track before, and the stage track comes back when the fight is over. The tracks were made with `make_music.py` (2-6 takes each; in the game: stage_walk take 1, battle_normal take 4, boss_mini take 3, boss_stage take 1, boss_final take 1; every take is in `Build/art_out/audio/music/`). `music.forest_battle` stays in the manifest, unused. **Size** (the owner, 2026-11-14: about 30 % of the made size): every track in the game is re-encoded at 24 kHz, Vorbis quality 1 (about 0.2-0.4 MB each, 1.6 MB in all), e.g. `tools/audio/mp3_to_ogg.py` with a target rate, or ffmpeg `-ar 24000 -c:a libvorbis -q:a 1`; `make_music.py` still writes 48 kHz, 160 kbps, so a new track is shrunk the same way when it goes in.

**More battle music and sounds** (2026-12-25; docs/gameplay/42 §0): a normal battle's track is now chosen by the floor's look (`"music"` `"byLook"`), and `music.forest_battle` is in use. New: seven places (`music.battle_village`, `_crypt`, `_cave`, `_crystal`, `_shadow`, `_desert`, `_ice`), `music.boss_chapter` with `music.boss_chapter_low` for its second phase, `music.boss_hollow`, and the short `music.battle_win` and `music.battle_lose`. All music is 4.1 MB. The 61 sounds of what is hit and of the monsters' voices (`sfx.hit_*`, `cry_*`, `die_*`, `roar_*`, `heartbeat`) are made by `python tools/audio/make_monster_sfx.py`.

The `unit.audio_ogg_test` test checks every `sfx.*` and `music.*` key decodes the way the game plays it, every file in those folders has a key, every sound the data names is a key, and music keeps playing past its end. The game itself only prints `[audio] cannot play` for a bad sound.

**A sound bound to its owner:** `Audio::f_PlayOwned(key)` plays a sound and returns its id; `f_StopOwned(id, fadeMs)` stops it early (with a fade) and `f_OwnedPlaying(id)` says if it still plays. A monster's sounds go through it (`Game::f_PlayFoeSound`), so its death can stop, fade or keep them (CLAUDE.md "Battle effects belong to their monster").

**MP3s from elsewhere:** `tools\convert_mp3_to_ogg.cmd` converts every MP3 in a folder and all its sub-folders to an OGG beside it (`song.mp3` → `song.ogg`; the MP3 is kept, and an OGG newer than its MP3 is skipped). Double-click it to pick the folder, then the **target frequency** (keep, 44100, 32000, 22050, 16000 or 11025 Hz: lower is smaller), music or sound effects, and whether to convert again; a last window says how many were converted, which failed, and the MB before and after. From a console: `tools\convert_mp3_to_ogg.cmd <folder>` (music quality, 160 kbps), `--rate 22050` (the frequency), `--sfx` (sound-effect quality), `--force` (convert again), `--no-gui` (no windows; exit 1 on a failure). A frequency only goes down (a file already under it keeps its own), and with one, music is encoded by quality (Vorbis q 4) instead of 160 kbps: at a fixed bitrate a lower frequency does not make the file smaller (measured: 22050 Hz at 160 kbps was bigger than 44100 Hz) and 11025 Hz fails. A 20 s tone: 57 KB at 44100 Hz, 37 KB at 22050, 28 KB at 16000. A file whose OGG is not smaller than its MP3 is listed with both sizes and how much bigger (a short or already small MP3 can grow: 8.4 → 10.5 KB); the OGG is kept. A low-rate MP3 that cannot take 160 kbps is encoded by quality instead. It is `tools/audio/mp3_to_ogg.py`, using `ogg.py`'s `convert`.

**ffmpeg** writes the OGG files (`tools/audio/ogg.py`). **On a new PC, double-click `tools\get_ffmpeg.cmd` once:** it downloads [BtbN's ffmpeg 9.0 LGPL build](https://github.com/BtbN/FFmpeg-Builds/releases) (about 170 MB) into `tools\ffmpeg\`, which is not in git, and checks it against the SHA-256 list in the same release. The build is refreshed daily, so two PCs can get slightly different builds of 9.0. The tools look at `TOMS_FFMPEG`, then `tools\ffmpeg\`, then PATH. It is for making sounds only and does not ship with the game. The game does not need it: it decodes OGG with `stb_vorbis` (`src/third_party/stb/stb_vorbis.c`, v1.22, public domain).

## 4. Licences

- **ACE-Step 1.5:** the [official licence file](https://raw.githubusercontent.com/ace-step/ACE-Step-1.5/main/LICENSE) is MIT (checked 2026-11-07), which allows commercial use. Check it again before a release.
- **Stable Audio 3 Medium** (the bosses' music): Stability AI Community License, free for commercial use under US$1M yearly revenue. Check it again before a release.
- **Stable Audio Open and TangoFlux** are non-commercial without a licence from Stability AI, so they are not used here.
- **The recipes** use no model and no outside samples.
- **stb_vorbis** is public domain or MIT, as its user chooses.

## 5. First setup, once

For sound effects and music, run `tools\get_ffmpeg.cmd`. For music, also:

Download the files of `MODELS` in `tools/audio/make_music.py` into ComfyUI's model folders of the same names (here `D:/Work/AI/models`): four for ACE-Step 1.5 XL SFT (15 GB) from [Comfy-Org/ace_step_1.5_ComfyUI_files](https://huggingface.co/Comfy-Org/ace_step_1.5_ComfyUI_files), two for Stable Audio 3 Medium (10 GB) from [Comfy-Org/stable-audio-3](https://huggingface.co/Comfy-Org/stable-audio-3). They are not in git.

## 6. What went wrong here, and how it was fixed

On ComfyUI 0.21.1 with PyTorch 2.6 (RTX 4070), ACE-Step made bad numbers (NaN) in its default 16-bit format for anything longer than a short clip: 10 s worked, 31 s and 60 s did not. With the planning step on, ComfyUI **crashed**. With it off, ComfyUI **reported success and saved a flat signal with no sound**. Forcing 32-bit (`--force-fp32`) worked, but took about 3 minutes.

**Updating fixed it** (2026-11-07):

| | Before | Now |
|---|---|---|
| ComfyUI | 0.21.1 | **0.44.2** |
| PyTorch | 2.6.0 (CUDA 12.4) | **2.14.1 (CUDA 13.0)**, torchvision 0.29.1, torchaudio 2.11.0 |
| 30 s of music, default settings | Crash | **13 s** |
| 60 s of music, default settings | Crash | **16 s** |

Since 2026-12-31 it is **0.50.0**, with the same PyTorch. ComfyUI 0.44 needs PyTorch 2.7 or newer: with 2.6 it does not start. `--force-fp32` is no longer used.

**What the script still does:**

- It starts ComfyUI with `--disable-all-custom-nodes`, because music needs none of the art add-ons and they start slowly. A ComfyUI that is already running also works, with its add-ons.
- It refuses to write a silent result, in case this ever comes back.

**Checked on the art side:** every add-on loads, and an SDXL image with `comfyui-inspyrenet-rembg` background removal generates correctly. **Not run yet:** the full art workflows of [20_CHARACTER_ART.md](20_CHARACTER_ART.md), with ControlNet and IPAdapter; Hunyuan3D and Florence2 generation. `comfyui-rmbg` prints `No module named 'triton'` for its SAM3 node, as it did before the update.

**To go back:** in `AIGamestyle/_comfyui/ComfyUI`, run `git checkout v0.21.1`, then `.venv\Scripts\python -m pip install -r requirements.txt` and `.venv\Scripts\python -m pip install torch==2.6.0 torchvision==0.21.0 torchaudio==2.6.0 --index-url https://download.pytorch.org/whl/cu124`. Music then needs `--force-fp32` again.

## 7. Three music models, and why some sounds were shrill (2026-12-26)

The owner found the sound uncomfortable and too shrill. Measured, not heard:

- **Sound effects made by formula** are plain tones. The parry and the crystal hits have 80 to 100 % of their energy at 2 to 5 kHz.
- **The music's peaks were cut flat:** the model's sound went over full scale and the FLAC cut it. `make_music.py` now saves 9 dB quieter, so nothing is cut.
- **The words asked for it:** "bright, energetic, constant intensity". Words such as "warm mellow tone, soft low-passed highs" leave much less high sound.

| `--model` | What | 45 s takes | Licence |
|---|---|---|---|
| `xl-sft` (default) | ACE-Step 1.5 XL SFT, 50 steps | 20 s | MIT |
| `stable3` | Stable Audio 3 Medium, instrumental only | 4 s | Stability AI Community License: free under US$1M yearly revenue |
| `turbo` | ACE-Step 1.5 Turbo, the first one | 8 s | MIT |

| Energy above 2 kHz | In the game | `turbo`, gentle words | `xl-sft` | `stable3` |
|---|---|---|---|---|
| battle_village | 2.1 % | 0.6 % | 0.5 % | 0.5 % |
| battle_normal | 3.2 % | 0.1 % | 0.2 % | 0.6 % |
| boss_chapter | 3.1 % | 0.8 % | 0.3 % | 0.9 % |

`python tools/audio/compare_music.py` makes the same pieces with each model at one loudness: open `Build/art_out/audio/compare/index.html`. The files each model needs
are in `MODELS` in `make_music.py`, from [Comfy-Org/ace_step_1.5_ComfyUI_files](https://huggingface.co/Comfy-Org/ace_step_1.5_ComfyUI_files) and
[Comfy-Org/stable-audio-3](https://huggingface.co/Comfy-Org/stable-audio-3).

## 8. How the game's music is made (2026-12-26)

The models named here were replaced by ACE-Music-V1-Flash on 2026-12-31 (§9); the tool, transitions and loudness are the same.

The owner listened: both new models are better than the old music. **ACE-Step 1.5 XL SFT for the places, Stable Audio 3 Medium for the bosses** (its choir is good), with softer transitions. This replaces the tracks, sizes and volumes in section 3.

`tools/audio/game_music.json` lists every track: model, tempo, key, words and the takes to try. `python tools/audio/make_game_music.py [names]` makes them into `Build/art_out/audio/game_music/`, with a page to listen (old and new); `--to-game` copies them in.

| Where the change was hard | Now |
|---|---|
| The boss track fell 11 dB in its first 3 s | Slow jumps in loudness are evened out, all the way round the loop |
| A loud end jumped to a quiet start at each repeat | The repeat is where the end is most like the start, with a 4 s fade; if they are not alike, Stable Audio 3 makes the seconds around the join anew |
| A boss's second half was another piece, in 0.4 s | It is a variation of the first, of the same length, and goes on from the same place over 3 s. Vorkath and the Hollow God have their own (`music.boss_final_low`, `music.boss_hollow_low`) |
| Walking to a fight: 0.4 s. Back: 1.2 s | 1.2 s and 2.5 s |

The times are in `battle.json` `"music"`: `"fadeInMs"`, `"secondFadeInMs"`, `"stageFadeInMs"`, `"fadeOutMs"`, `"resultFadeOutMs"` (the fight's music under the victory piece).

**Faster fights** (the owner, the same day: "too soft", quicker, with beats, for tension): fights went from 96–120 to 132–156 beats a minute, with driving drums. A track's `"style"` in `game_music.json` is `"battle"` or `"calm"` (walking, victory, defeat). The tool measures how strong the beat is and prefers those takes, and it turns the high sound down to 2.5 % when drums bring more.

**Loudness and size:** every track is at -18 LUFS with its peaks free (they were at about -12.5), and `"volume"` went from 0.45 to 0.95, `"stageVolume"` from 0.35 to 0.55, so walking is about as loud as before and fights a little louder. Files are 32 kHz, Vorbis quality 3: 0.45 to 0.9 MB a loop, 10.0 MB in all (it was 4.2 MB; the web build would download the difference).

The takes were chosen by measurement. For another take, change `"seeds"`. The music before is in `Build/art_out/audio/music_before_20261226/`, the soft version in `music_soft_20261226/` beside it.

## 9. ACE-Music-V1-Flash, in use (2026-12-31)

A newer music model. After eight trial tracks (2026-12-30) the owner chose it, and all 17 tracks were made again with it, from the words in `game_music.json`
(`"model": "ace-flash"`). The bosses' second halves and the seconds around a loop's join still come from Stable Audio 3, because this model cannot
start from a sound. The music before is in `Build/art_out/audio/music_before_ace_flash/`.

- **Where it is:** `D:\Work\AI\models\checkpoints\ace_music_v1_flash_int8_convrot.safetensors` (6.9 GB). It needs the newer ComfyUI in `D:\Work\AI\ComfyUI-d3d` (port 8190).
- **What it costs on the RTX 4070:** 26 to 36 s for a track of 50 to 80 s; the card was at 10.6 to 10.9 GB with other programs.
- **Licence:** its own community licence. The music may be used in a game that is sold, while yearly income stays under USD 500,000; above that a written licence is needed. The music
  itself needs no credit. Not allowed: training another AI on it.
- **Four victory pieces** (2026-12-31, the owner: "should more cheer up", then chose four of eight): a heroic fanfare, a village festival, a playful jingle and a big celebration. A win plays
  one of them, never the same twice in a row: `battle.json` `"music"` `"result"` `"win"` is a key or a list. They use the style `"cheer"`, may have more high sound (`"high"`, 7 %), and
  end on their home chord (`"chord"`: between which seconds), because the model just stops at the length asked for.
- **Measured:** every track is at -18 LUFS, as before. The share above 2 kHz is 0 to 3.1 %. The final boss is the highest (3.1 %): in the trial the battles had more sound above
  5 kHz than the old ones, so listen there first if something is too sharp (§7). A second half is exactly as long as its first. 23 files with the new victory pieces, 11.2 MB (it was 10.0 MB).

## 10. The game's song, with a singer (2026-12-31)

`python tools/audio/make_song.py` makes the title's song ([gameplay 52](../gameplay/52_TITLE_SONG.md)) from `tools/audio/song.json` with ACE-Music-V1-Flash: its words, two voices
(girl, boy), three takes of each, with a page to listen: `Build/art_out/audio/song/index.html`. `--to-game girl_13` puts one into the game.

- **Cost:** 70 to 110 s a take of 3 minutes. It uses the ComfyUI at port 8188 when that one runs.
- **File:** 44.1 kHz, quality 4 (the other music: 32 kHz, quality 3), 2.5 to 2.8 MB, at the same -18 LUFS. Its highs are left as they are.
- **Not checked by a tool:** whether every word is sung clearly. Listen for that.
