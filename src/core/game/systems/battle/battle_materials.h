// battle_materials.h -- what a monster is made of and how it cries out (docs/gameplay/42_MODERN_BATTLE.md sections 6.1 and 9):
// a blow on stone rings and throws chips, one on jelly splashes. battle.json:
//
//   "materials": {"default", "volume": {style: 0..1}, "scale": {style: x}, <name>: {"sounds": [keys], "fx": effect}}
//   "voices":    {"default", <name>: {"hurt": [keys], "die": [keys], "roar": [keys]}}
// enemies.json names a monster's own: "material", "voice". A list never plays the same one twice running.
//
// Pure logic: no audio, no drawing. The battle makes it once and plays what it answers.
#pragma once

#include <json.hpp>

#include <cstddef>
#include <map>
#include <string>

namespace toms {

struct sMaterialHit {
    std::string m_strSound, m_strFx;             // "": none
    float m_fVolume = 1.0f, m_fScale = 1.0f;     // the sound's, the effect's
};

class cBattleMaterials {
public:
    void f_SetRules(const nlohmann::json& l_jMaterials, const nlohmann::json& l_jVoices);
    sMaterialHit f_Hit(const std::string& l_strMaterial, const std::string& l_strStyle);         // l_strStyle: how good the blow was
    std::string f_Voice(const std::string& l_strVoice, const std::string& l_strWhat);            // "hurt", "die", "roar"; "": silent

private:
    static const nlohmann::json& f_Row(const nlohmann::json& l_jAll, const std::string& l_strName);   // its own, else the default's
    std::string f_Next(const nlohmann::json& l_jRow, const char* l_pszList, const std::string& l_strOf);

    nlohmann::json m_jMaterials = nlohmann::json::object(), m_jVoices = nlohmann::json::object();
    std::map<std::string, size_t> m_mapNext;     // which of a list comes next
};

}  // namespace toms
