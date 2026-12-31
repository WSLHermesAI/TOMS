// Audio.h — minimal sound-effects subsystem (miniaudio, single-header).
// Plays one-shot OGG SFX and one looping OGG music track, each named by its key in assets/media/resources.json (the host
// gives it the way to turn a key into a path: no file name is written here). Same interface on desktop (native device backends)
// and the Emscripten/browser build (miniaudio's Web Audio backend). Degrades
// to no-op when no audio device/context is available (e.g. headless CI /
// lavapipe), so the game never crashes for lack of sound.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <map>
#include <vector>
#include "object.h"   // Trackable base (Audio is leak-tracked)

struct sAudio : public cTrackable {
    using PathOfKey = std::function<std::string(const std::string&)>;
    bool f_Init(PathOfKey l_fnPathOf);
    void f_Play(const std::string& l_strKey);    // a key: toms::key::g_pszSfxWalk, or "sfx.walk" from data
    // The same, at a pitch (1 = as recorded, 2 = an octave up; the length changes with it) and a volume (0..1).
    void f_Play(const std::string& l_strKey, float l_fPitch, float l_fVolume = 1.0f);
    // A sound bound to its owner (a monster: CLAUDE.md "Battle effects belong to their monster"): the same, and its id, so
    // the owner can stop it early (f_StopOwned: a fade, 0 = at once) or ask if it still plays. 0: nothing plays.
    uint32_t f_PlayOwned(const std::string& l_strKey, float l_fPitch = 1.0f, float l_fVolume = 1.0f);
    void f_StopOwned(uint32_t l_uId, int l_iFadeMs = 120);
    bool f_OwnedPlaying(uint32_t l_uId) const;
    // The looping music. The same key again changes nothing; another fades over it. It plays through the same engine, so
    // the background mute covers it. Without a sound device the key is still kept, and nothing plays.
    // l_bSamePlace: it goes on from the place in the music the one before it had come to (a boss's second part, made to the
    // same length and beat as its first), so the change is one of sound, not of piece.
    void f_PlayMusic(const std::string& l_strKey, float l_fVolume, int l_iFadeInMs, bool l_bSamePlace = false);
    void f_StopMusic(int l_iFadeOutMs);
    // A song: music played once, not round and round, from its start (docs/gameplay/52). f_SongOn: it is the music now, also when it
    // has come to its end (f_MusicPlaying is false then); other music or f_StopMusic ends it.
    void f_PlaySong(const std::string& l_strKey, float l_fVolume);
    bool f_SongOn() const { return m_bSong && !m_strMusicKey.empty(); }
    // The music now: its share of the volume it was started with, and dull (only its low notes: the hero nearly beaten).
    // Asked every frame of a fight; a new track starts full and clear.
    void f_SetMusicMood(float l_fLevel, bool l_bDull);
    const std::string& f_MusicKey() const { return m_strMusicKey; }
    bool f_MusicPlaying() const;
    // The music whose file was not here yet (the web, still downloading it), tried again: when files have arrived.
    void f_RetryMusic();
    void f_SetVolume(float l_fV);              // 0..1 master
    bool f_Available() const { return m_bOk; }
    // A run in the background (hidden, minimized, without focus, a scripted test) has volume 0 for everything the
    // engine plays, a sound already playing too (a project rule, CLAUDE.md). The host calls this every frame: the
    // SDL main loop and the editors' viewport. It keeps the master volume for when the run comes back.
    static void f_SetBackgroundMuted(bool l_bMuted);
    static bool f_BackgroundMuted();
    // A run nobody hears or sees (a replay's jump, an offscreen auto-play run; docs/gameplay/34 §6.7): no sound is started
    // at all (f_Play, f_PlayOwned: 0). Starting one costs about 0.2 ms, muted or not. The music is followed by key only (its
    // file is read and decoded when the skip ends, the last one asked for).
    static void f_SetSkipSounds(bool l_bSkip);
    static bool f_SkipSounds();
    ~sAudio();
private:
    void f_ApplyVolume();
    void f_ReapMusic(bool l_bAll);
    bool m_bOk = false;
    PathOfKey m_fnPathOf;
    std::string m_strMusicKey;
    float m_fMusicLevel = 1.0f;
    bool m_bMusicDull = false;
    bool m_bSong = false;                    // f_PlaySong's: not repeated
    void* m_pMusic = nullptr;                // the track playing
    std::vector<void*> m_vFadingMusic;       // tracks fading out
    float m_fMaster = 1.0f;
    bool m_bMusicWaiting = false;            // asked for while sounds were skipped: started when the skip ends
    bool m_bMusicMissing = false;        // its file could not be read (f_RetryMusic)
    float m_fMusicMissingVolume = 1.0f;
    int m_iMusicMissingFadeMs = 0;
    float m_fMusicWaitingVolume = 1.0f;
    void* m_pEngine = nullptr;               // ma_engine* (opaque to avoid pulling the 4MB header into every TU)
    TOMS_OBJECT(Audio)
};
