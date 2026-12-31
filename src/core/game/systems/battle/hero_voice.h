// hero_voice.h -- the hero's shouts with his attacks (the owner, 2026-12-31; docs/gameplay/42 §9.3): one of his weapon's few, at random and
// never the same twice in a row, once an attack (not at each cut of a combo). battle.json "heroVoice":
//   "attack": { voice: [sound keys] }; "weapons": { weapon: voice } (one not named: the voice of its own name, else none); "attackVolume"
//
// It only picks: the battle plays it. Its dice are its own, so a replay's dice are not touched.
#pragma once

#include "json_fwd.h"

#include <map>
#include <random>
#include <string>
#include <vector>

namespace toms {

class cHeroVoice {
public:
    void f_SetRules(const nlohmann::json& l_jVoice);
    std::string f_Attack(const std::string& l_strWeapon);   // the shout of the attack that begins ("": none, or it was heard already)
    void f_AttackOver() { m_bHeard = false; }                // the next one may shout again
    float f_Volume() const { return m_fVolume; }

private:
    std::map<std::string, std::vector<std::string>> m_mapCries;
    std::map<std::string, std::string> m_mapWeapons;
    std::minstd_rand m_oDice{std::random_device{}()};
    std::string m_strLast;
    float m_fVolume = 1.0f;
    bool m_bHeard = false;
};

}  // namespace toms
