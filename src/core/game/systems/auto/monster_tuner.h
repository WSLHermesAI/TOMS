// monster_tuner.h -- pause a fight and tune its monsters (docs/gameplay/34 §6.3): in a replay, in auto-play and, with the
// debug switch on, in any battle (F9). A panel lists each monster of the fight with its numbers (HP, ATK, DEF, EXP, gold,
// its attack interval, its dodge and crit, its INT and its resistances); a change can be tried on this fight at once,
// and Save writes it to enemies.json (only those fields: the file keeps its layout) with an entry in the tuning log
// docs/gameplay/balance/adjustableParameters.json (what, old -> new, when, by which tool and why; Q193).
//
// Its own object (docs/project/12 §8): the game makes it once, hands it the fight's monsters each frame it is shown
// (sTuneFrame) and answers its two events: apply to the fight, save to the file. The text edits are pure functions (unit
// tested: monster_tuner_test.cpp).
#pragma once
#include <functional>
#include <json.hpp>
#include <map>
#include <string>
#include <vector>

namespace toms {

// A monster's tunable numbers by field: "hp", "atk", "def", "exp", "gold", "atk_interval_ms", "eva", "dex", "magic.int",
// "magic.resist.<element>"
using tTuneValues = std::map<std::string, double>;

struct sTuneChange {
    std::string m_strId, m_strField;
    nlohmann::json m_jOld, m_jNew;   // (null: it was not there)
};

struct sTuneFoe {
    int m_iIndex = 0;                // its place in the fight
    std::string m_strId, m_strName;
    int m_iHpNow = 0;
    bool m_bDown = false;
    tTuneValues m_mapFight;          // its numbers in this fight
    tTuneValues m_mapFile;           // its numbers in enemies.json
};

struct sTuneFrame {
    bool m_bPaused = false;          // the game is paused (F9, or the replay's pause)
    bool m_bInBattle = false;
    std::vector<sTuneFoe> m_vFoes;
    std::string m_strLastSave;       // what the last Save did (or why it could not)
};

class cMonsterTuner {
public:
    static const std::vector<std::string>& f_Fields();   // the top-level fields, in the panel's order
    // A monster's numbers as enemies.json has them (fields it lacks: the game's defaults)
    static tTuneValues f_ValuesOf(const nlohmann::json& l_jMonster, const std::vector<std::string>& l_vElements);
    // enemies.json's text with these fields of l_strId set, its layout kept (a field it lacks is added after its "hp"
    // line); the changes made. False: l_strErr says why (no such monster, a "magic" over several lines).
    static bool f_SetFields(std::string& l_strText, const std::string& l_strId, const tTuneValues& l_mapNew,
                            std::vector<sTuneChange>& l_vChanges, std::string& l_strErr);
    // adjustableParameters.json's text with one more entry (the layout tools/balance/apply_dq3_curve.py writes)
    static std::string f_AppendLog(const std::string& l_strLogText, const std::string& l_strDate, const std::string& l_strTool,
                                   const std::string& l_strWhat, const std::vector<sTuneChange>& l_vChanges, const std::string& l_strWhy);

    // ---- the panel (ImGui; drawn by the game when paused in a battle)
    void f_SetOnApply(std::function<void(int, const tTuneValues&)> l_fn) { m_fnApply = std::move(l_fn); }
    void f_SetOnSave(std::function<void(const std::string&, const tTuneValues&, const std::string&)> l_fn) { m_fnSave = std::move(l_fn); }
    void f_Draw(const sTuneFrame& l_oF);

private:
    std::function<void(int, const tTuneValues&)> m_fnApply;
    std::function<void(const std::string&, const tTuneValues&, const std::string&)> m_fnSave;
    std::map<std::string, tTuneValues> m_mapEdit;   // the panel's values by monster id (kept while the fight lasts)
    std::string m_strFightKey;                      // the fight they belong to (its monsters' ids)
    char m_szWhy[256] = {};
};

}  // namespace toms
