// battle_music.h -- what a fight sounds like now (docs/gameplay/42_MODERN_BATTLE.md section 9): the track for its place, its boss
// and how far the fight is, how loud it is, when it goes dull and the hero's heart is heard. battle.json "music":
//
//   "normal": the key when nothing else fits; "byLook": {look: key}; "boss": {tier: key} (enemies.json "bossTier")
//   "fadeInMs": how long a track takes to come in over the one before; "secondFadeInMs": the same for a boss's second part
//   "duck":  {"level": 0..1, "inMs", "outMs"}: quieter while a banner introduces someone
//   "lowHp": {"below": share of his HP, "sound": key, "everyMs"}: the music dull and a heartbeat
//   "result": {"win": key, "lose": key}: a short piece when the fight is over (played once); a list of keys: one of them, never the
//   same twice in a row
// An enemy's own: "music": key, or {"start": key, "low": key, "lowAt": share of its HP}: the second part from there on.
// The second part is a variation of the first, as long as it and on the same beat (tools/audio/make_game_music.py): it goes on
// from the same place in the music.
//
// Pure logic: no audio. The battle makes it once, tells it the situation each frame and does what it answers.
#pragma once

#include <json.hpp>

#include <random>
#include <string>

namespace toms {

struct sMusicScene {
    std::string m_strLook;           // the floor's look
    nlohmann::json m_jOwn;           // the boss's own ("music" of its record; null: none)
    std::string m_strTier;           // its tier ("": no boss)
    float m_fBossHp = 1.0f;          // its share of HP
};

struct sMusicNow {
    float m_fLevel = 1.0f;           // of the track's volume
    bool m_bDull = false;            // he is nearly beaten
    bool m_bHeartbeat = false;       // his heart beats in this frame
};

class cBattleMusic {
public:
    void f_SetRules(const nlohmann::json& l_jMusic);
    void f_Start();                                             // a new fight: its first part, full volume
    std::string f_Track(const sMusicScene& l_oS);               // the key that should play; a boss's second part stays once reached
    bool f_InSecondPart() const { return m_bSecond; }           // (f_Track said it)
    int f_FadeInMs() const { return m_bSecond ? m_iSecondFadeMs : m_iFadeMs; }   // for the track f_Track gave last
    sMusicNow f_Update(int l_iDtMs, bool l_bIntroduced, float l_fHeroHp, bool l_bFighting);
    std::string f_Result(bool l_bWon);                          // the short piece at the end ("": none); of a list, another each time
    std::string f_Heartbeat() const { return m_strBeat; }

private:
    nlohmann::json m_jRules = nlohmann::json::object();
    std::string m_strBeat, m_strLastResult;
    std::minstd_rand m_oDice{std::random_device{}()};           // (only for what is heard: a replay need not match)
    float m_fDuck = 0.4f, m_fLowHp = 0.0f, m_fLevel = 1.0f;
    int m_iDuckInMs = 200, m_iDuckOutMs = 600, m_iBeatEveryMs = 1000, m_iBeatMs = 0;
    int m_iFadeMs = 400, m_iSecondFadeMs = 400;
    bool m_bSecond = false;
};

}  // namespace toms
