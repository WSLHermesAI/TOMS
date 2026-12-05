#include "encounter.h"

namespace toms {

const char* f_ToString(eEncounterKind l_eK) {
    switch (l_eK) {
        case eEncounterKind::DirectBattle: return "direct_battle";
        case eEncounterKind::DialogueGate: return "dialogue_gate";
        case eEncounterKind::StoryTrigger: return "story_trigger";
        case eEncounterKind::Merchant:     return "merchant";
    }
    return "direct_battle";
}

bool f_TryParseEncounterKind(const std::string& l_strS, eEncounterKind& l_eOut) {
    if (l_strS == "direct_battle") { l_eOut = eEncounterKind::DirectBattle; return true; }
    if (l_strS == "dialogue_gate") { l_eOut = eEncounterKind::DialogueGate; return true; }
    if (l_strS == "story_trigger") { l_eOut = eEncounterKind::StoryTrigger; return true; }
    if (l_strS == "merchant")      { l_eOut = eEncounterKind::Merchant;     return true; }
    return false;
}

eEncounterKind f_EncounterKindFromString(const std::string& l_strS) {
    eEncounterKind l_eK;
    return f_TryParseEncounterKind(l_strS, l_eK) ? l_eK : eEncounterKind::DirectBattle;
}

eEncounterKind f_ResolveEncounterKind(const std::string& l_strEntityKind, const std::string& l_strOverrideStr) {
    eEncounterKind l_eK;
    if (!l_strOverrideStr.empty() && f_TryParseEncounterKind(l_strOverrideStr, l_eK)) return l_eK;
    if (l_strEntityKind.rfind("monster:", 0) == 0) return eEncounterKind::DirectBattle;
    if (l_strEntityKind.rfind("npc:", 0) == 0)     return eEncounterKind::StoryTrigger;
    return eEncounterKind::DirectBattle;
}

} // namespace toms
