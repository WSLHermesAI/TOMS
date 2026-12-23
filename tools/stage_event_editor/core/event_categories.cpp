// event_categories.cpp -- see event_categories.h.
#include "event_categories.h"

#include "event_places.h"

#include <algorithm>
#include <cstdlib>

namespace stage {

namespace {

const char* const g_pszMain = "main";
const char* const g_pszSide = "side";
const char* const g_pszGemStart = "gem_";
const char* const g_pszKeyStart = "key_";

const Json& f_At(const Json& l_jJ, const char* l_pszK) {
    static const Json l_jNone;
    if (!l_jJ.is_object()) return l_jNone;
    const auto l_itV = l_jJ.find(l_pszK);
    return l_itV == l_jJ.end() ? l_jNone : *l_itV;
}
std::string f_Word(const Json& l_jJ, const char* l_pszK) {
    const Json& l_jV = f_At(l_jJ, l_pszK);
    return l_jV.is_string() ? l_jV.get<std::string>() : std::string();
}
double f_Number(const Json& l_jJ, const char* l_pszK) {
    const Json& l_jV = f_At(l_jJ, l_pszK);
    return l_jV.is_number() ? l_jV.get<double>() : 0.0;
}
bool f_Starts(const std::string& l_strS, const char* l_pszP) { return l_strS.rfind(l_pszP, 0) == 0; }
bool f_Any(const std::set<std::string>& l_setA, const std::set<std::string>& l_setB) {
    return std::any_of(l_setA.begin(), l_setA.end(), [&](const std::string& l_strS) { return l_setB.count(l_strS) > 0; });
}

// "F05" -> 5; 0 for a place that is no tower floor
double f_FloorNumber(const std::string& l_strPlace) {
    return l_strPlace.size() > 1 && l_strPlace[0] == 'F' ? (double)std::atoi(l_strPlace.c_str() + 1) : 0.0;
}

// What decides an ending, and which quests pay a gem: read once for all events.
struct sWorld {
    std::set<std::string> m_setEndingFlags, m_setEndingCounters;
    std::set<std::string> m_setGemFlags, m_setGemMissions;

    explicit sWorld(const cEventProject& l_oP) {
        // the first ending that fits is played, so the ones after an ending that always fits are never reached
        for (const Json& l_jE : f_At(l_oP.m_jEndings, "endings")) {
            f_EndingReads(f_At(l_jE, "requires"));
            if (f_Word(f_At(l_jE, "requires"), "type") == "always") break;
        }
        for (const Json& l_jM : l_oP.m_jMissions) {
            if (!f_Starts(f_Word(l_jM, "rewardItemId"), g_pszGemStart)) continue;
            m_setGemMissions.insert(f_Word(l_jM, "missionId"));
            if (const Json& l_jO = f_At(l_jM, "objective"); f_Word(l_jO, "type") == "flag") m_setGemFlags.insert(f_Word(l_jO, "targetId"));
        }
    }
    void f_EndingReads(const Json& l_jC) {
        if (const std::string l_strF = f_Word(l_jC, "flag"); !l_strF.empty()) m_setEndingFlags.insert(l_strF);
        if (const std::string l_strN = f_Word(l_jC, "counter"); !l_strN.empty()) m_setEndingCounters.insert(l_strN);
        if (l_jC.is_structured()) for (const Json& l_jX : l_jC) f_EndingReads(l_jX);
    }
};

// Everything an event does, in its own actions and in the dialogues it opens.
struct sDoes {
    std::set<std::string> m_setTypes, m_setGives, m_setFlags, m_setCounters, m_setClaims, m_setDialogues;
    bool m_bStronger = false, m_bGold = false, m_bHeal = false, m_bHurt = false;

    void f_Walk(const Json& l_jJ) {
        if (l_jJ.is_object()) f_Record(l_jJ);
        if (l_jJ.is_structured()) for (const Json& l_jX : l_jJ) f_Walk(l_jX);
    }
    void f_Record(const Json& l_jR) {
        const std::string l_strT = f_Word(l_jR, "type");
        if (l_strT.empty()) return;
        m_setTypes.insert(l_strT);
        if (l_strT == "startDialogue") m_setDialogues.insert(f_Word(l_jR, "dialogue"));
        else if (l_strT == "give") m_setGives.insert(f_Word(l_jR, "itemId"));
        else if (l_strT == "setFlag") m_setFlags.insert(f_Word(l_jR, "flag"));
        else if (l_strT == "rescue") m_setFlags.insert("home." + f_Word(l_jR, "npc"));
        else if (l_strT == "addCounter") m_setCounters.insert(f_Word(l_jR, "counter"));
        else if (l_strT == "claimMission") m_setClaims.insert(f_Word(l_jR, "missionId"));
        else if (l_strT == "addStat") f_Stat(f_Word(l_jR, "stat"), f_Number(l_jR, "delta"));
    }
    void f_Stat(const std::string& l_strStat, double l_dDelta) {
        if (l_strStat == "hp") { m_bHeal |= l_dDelta > 0; m_bHurt |= l_dDelta < 0; }
        else if (l_strStat == "gold") m_bGold |= l_dDelta > 0;
        else if (l_strStat == "atk" || l_strStat == "def" || l_strStat == "str" || l_strStat == "maxhp") m_bStronger |= l_dDelta > 0;
    }
    bool f_Has(const char* l_pszType) const { return m_setTypes.count(l_pszType) > 0; }
    bool f_GivesNamed(const char* l_pszStart) const {
        return std::any_of(m_setGives.begin(), m_setGives.end(), [&](const std::string& l_strI) { return f_Starts(l_strI, l_pszStart); });
    }
    bool f_GivesOther() const {
        return std::any_of(m_setGives.begin(), m_setGives.end(), [](const std::string& l_strI) { return !f_Starts(l_strI, g_pszGemStart) && !f_Starts(l_strI, g_pszKeyStart); });
    }
};

sDoes f_DoesOf(const cEventProject& l_oP, const Json& l_jE) {
    sDoes l_oD;
    l_oD.f_Walk(f_At(l_jE, "actions"));
    l_oD.m_setDialogues.insert(f_Word(l_jE, "dialogue"));
    const std::set<std::string> l_setOpen = l_oD.m_setDialogues;
    for (const std::string& l_strD : l_setOpen) if (!l_strD.empty()) l_oD.f_Walk(f_At(l_oP.m_jS["dialogues"], l_strD.c_str()));
    return l_oD;
}

void f_AddGives(const Json& l_jE, const sDoes& l_oD, const sWorld& l_oW, std::set<std::string>& l_setOut) {
    const auto l_fnPut = [&](bool l_bIs, const char* l_pszId) { if (l_bIs) l_setOut.insert(l_pszId); };
    const Json& l_jPick = f_At(f_At(l_jE, "extra"), "pickup");   // a small find's gift
    l_fnPut(l_oD.f_Has("unlockWeapon"), "weapon");
    l_fnPut(l_oD.f_GivesNamed(g_pszGemStart) || l_oD.m_bStronger || f_Any(l_oD.m_setFlags, l_oW.m_setGemFlags) || f_Any(l_oD.m_setClaims, l_oW.m_setGemMissions), "upgrade");
    l_fnPut(l_oD.f_Has("revealChest"), "chest");
    l_fnPut(l_oD.f_Has("rescue"), "shop");
    l_fnPut(l_oD.f_GivesOther(), "item");
    l_fnPut(l_oD.f_GivesNamed(g_pszKeyStart), "key");
    l_fnPut(l_oD.m_bGold || f_Number(l_jPick, "gold") > 0, "gold");
    l_fnPut(l_oD.m_bHeal || f_Number(l_jPick, "hp") > 0, "heal");
    l_fnPut(l_oD.m_bHurt || f_Number(l_jPick, "hp") < 0, "hurt");
    l_fnPut(f_At(l_jPick, "shard") == true, "shard");
}

void f_AddWhat(const std::string& l_strKind, const sDoes& l_oD, const sWorld& l_oW, std::set<std::string>& l_setOut) {
    const auto l_fnPut = [&](bool l_bIs, const char* l_pszId) { if (l_bIs) l_setOut.insert(l_pszId); };
    l_fnPut(l_strKind == "choice", "choice");
    l_fnPut(l_oD.f_Has("rescue"), "rescue");
    l_fnPut(l_strKind == "quest" || l_oD.f_Has("startMission"), "quest");
    l_fnPut(l_strKind == "comic", "comic");
    l_fnPut(l_oD.f_Has("ending") || f_Any(l_oD.m_setFlags, l_oW.m_setEndingFlags) || f_Any(l_oD.m_setCounters, l_oW.m_setEndingCounters), "ending");
}

void f_AddHow(const cEventProject& l_oP, const Json& l_jE, const sDoes& l_oD, std::set<std::string>& l_setOut) {
    const auto l_fnPut = [&](bool l_bIs, const char* l_pszId) { if (l_bIs) l_setOut.insert(l_pszId); };
    const std::string l_strOn = f_Word(f_At(l_jE, "trigger"), "on");
    const std::vector<std::string> l_vPlaces = l_oP.f_PlacesOf(f_Word(l_jE, "id"));
    const size_t l_nRandom = (size_t)std::count(l_vPlaces.begin(), l_vPlaces.end(), std::string(g_pszDungeonPlace));
    const bool l_bRepeat = f_At(l_jE, "once") == false;
    const bool l_bOnce = !l_bRepeat && l_vPlaces.size() <= 1;
    const bool l_bNeeds = !f_At(l_jE, "req").empty() || !f_At(l_jE, "reqRaw").is_null();
    l_fnPut(l_strOn == "talk", "talk");
    l_fnPut(l_strOn == "monsterDied", l_oD.f_Has("revealChest") ? "boss_kill" : "monster_kill");
    l_fnPut(l_strOn == "varChanged", "automatic");
    l_fnPut(l_bNeeds, "needs_first");
    l_fnPut(l_nRandom > 0 && l_nRandom == l_vPlaces.size(), "random");
    l_fnPut(l_vPlaces.size() - l_nRandom > 1, "many_floors");
    l_fnPut(l_bRepeat, "repeat");
    l_fnPut(l_bOnce, "once");
    l_fnPut(l_bOnce && (l_bNeeds || l_strOn == "talk" || l_strOn == "varChanged"), "easy_to_miss");
}

void f_AddToDo(const cEventProject& l_oP, const Json& l_jE, const sDoes& l_oD, std::set<std::string>& l_setOut) {
    const std::string l_strKind = f_Word(l_jE, "kind");
    const auto l_fnZh = [&](const char* l_pszW) { return !f_Word(l_oP.f_Text(f_Word(l_jE, l_pszW)), "zh_TW").empty(); };
    const bool l_bActs = !l_oD.m_setTypes.empty() || !f_At(l_jE, "next").empty() || !f_At(f_At(l_jE, "extra"), "pickup").is_null();
    if (l_oP.f_IsOrphan(l_jE)) l_setOut.insert("unused");
    if (!l_bActs && (l_strKind == "cache" || l_strKind == "relic" || l_strKind == "trap") && f_Word(l_jE, "dialogue").empty()) l_setOut.insert("no_effect");
    if (!l_fnZh("title") || !(l_fnZh("text") || l_fnZh("desc"))) l_setOut.insert("no_chinese");
}

std::vector<std::string> f_CategoriesOf(const cEventProject& l_oP, const Json& l_jE, const sWorld& l_oW, const std::vector<sCategoryGroup>& l_vGroups) {
    const sDoes l_oD = f_DoesOf(l_oP, l_jE);
    std::set<std::string> l_setAll, l_setHand;
    f_AddGives(l_jE, l_oD, l_oW, l_setAll);
    const bool l_bGives = std::any_of(l_setAll.begin(), l_setAll.end(), [](const std::string& l_strS) { return l_strS != "shard"; });
    f_AddWhat(f_Word(l_jE, "kind"), l_oD, l_oW, l_setAll);
    f_AddHow(l_oP, l_jE, l_oD, l_setAll);
    f_AddToDo(l_oP, l_jE, l_oD, l_setAll);
    for (const Json& l_jC : f_At(l_jE, "categories")) if (l_jC.is_string()) l_setHand.insert(l_jC.get<std::string>());
    if (l_setHand.empty() && !l_bGives && l_oD.m_setTypes.empty()) l_setAll.insert("lore");   // a line of text, perhaps with a shard
    std::vector<std::string> l_vOut;
    for (const sCategoryGroup& l_oG : l_vGroups)
        for (const sEventCategory& l_oC : l_oG.m_vCategories) if ((l_oC.m_bHand ? l_setHand : l_setAll).count(l_oC.m_strId)) l_vOut.push_back(l_oC.m_strId);
    return l_vOut;
}

}  // namespace

double f_FirstFloor(const cEventProject& l_oP, const Json& l_jE) {
    std::vector<std::string> l_vPlaces = l_oP.f_PlacesOf(f_Word(l_jE, "id"));
    if (const Json& l_jT = f_At(l_jE, "trigger"); f_Word(l_jT, "on") == "talk")
        if (const auto l_itN = l_oP.m_mapNpcPlaces.find(f_Word(l_jT, "npc")); l_itN != l_oP.m_mapNpcPlaces.end()) l_vPlaces = l_itN->second;
    double l_dMin = 0;
    for (const std::string& l_strP : l_vPlaces) {
        const double l_dF = f_FloorNumber(l_strP);
        if (l_dF > 0 && (l_dMin == 0 || l_dF < l_dMin)) l_dMin = l_dF;
    }
    // "once F05 is cleared"
    for (const Json& l_jL : f_At(l_jE, "req")) if (f_Word(l_jL, "type") == "stageCleared") l_dMin = std::max(l_dMin, f_FloorNumber(f_Word(l_jL, "stageId")));
    return l_dMin;
}

cEventCategories::cEventCategories(const cEventProject& l_oP) {
    f_ReadGroups(l_oP.m_jGroups);
    const sWorld l_oW(l_oP);
    std::vector<std::pair<double, std::string>> l_vByFloor;
    for (const Json& l_jE : l_oP.m_jS["events"]) {
        const std::string l_strId = f_Word(l_jE, "id");
        m_mapOf[l_strId] = f_CategoriesOf(l_oP, l_jE, l_oW, m_vGroups);
        const double l_dFloor = f_FirstFloor(l_oP, l_jE);
        l_vByFloor.push_back({l_dFloor > 0 ? l_dFloor : 1e9, l_strId});   // an event of no floor comes last
    }
    std::stable_sort(l_vByFloor.begin(), l_vByFloor.end(), [](const auto& l_oA, const auto& l_oB) { return l_oA.first < l_oB.first; });
    for (const auto& l_pairX : l_vByFloor) m_vOrder.push_back(l_pairX.second);
}

void cEventCategories::f_ReadGroups(const Json& l_jGroups) {
    for (const Json& l_jG : l_jGroups) {
        sCategoryGroup l_oG;
        l_oG.m_strId = f_Word(l_jG, "id");
        l_oG.m_jName = f_At(l_jG, "name");
        for (const Json& l_jC : f_At(l_jG, "categories")) {
            sEventCategory l_oC;
            l_oC.m_strId = f_Word(l_jC, "id");
            l_oC.m_strColor = f_Word(l_jC, "color").empty() ? f_Word(l_jG, "color") : f_Word(l_jC, "color");
            l_oC.m_jName = f_At(l_jC, "name");
            l_oC.m_jNote = f_At(l_jC, "note");
            l_oC.m_bHand = (f_Word(l_jC, "set").empty() ? f_Word(l_jG, "set") : f_Word(l_jC, "set")) == "hand";
            if (!l_oC.m_strId.empty()) l_oG.m_vCategories.push_back(l_oC);
        }
        m_vGroups.push_back(l_oG);
    }
}

const sEventCategory* cEventCategories::f_Category(const std::string& l_strId) const {
    for (const sCategoryGroup& l_oG : m_vGroups) for (const sEventCategory& l_oC : l_oG.m_vCategories) if (l_oC.m_strId == l_strId) return &l_oC;
    return nullptr;
}

const std::vector<std::string>& cEventCategories::f_Of(const std::string& l_strEventId) const {
    static const std::vector<std::string> l_vNone;
    const auto l_itE = m_mapOf.find(l_strEventId);
    return l_itE == m_mapOf.end() ? l_vNone : l_itE->second;
}

bool cEventCategories::f_HasAll(const std::string& l_strEventId, const std::set<std::string>& l_setIds) const {
    const std::vector<std::string>& l_vHas = f_Of(l_strEventId);
    return std::all_of(l_setIds.begin(), l_setIds.end(), [&](const std::string& l_strI) { return std::find(l_vHas.begin(), l_vHas.end(), l_strI) != l_vHas.end(); });
}

int cEventCategories::f_Count(const std::string& l_strId, const std::set<std::string>& l_setWith) const {
    std::set<std::string> l_setAll = l_setWith;
    l_setAll.insert(l_strId);
    return (int)std::count_if(m_vOrder.begin(), m_vOrder.end(), [&](const std::string& l_strE) { return f_HasAll(l_strE, l_setAll); });
}

std::vector<std::string> cEventCategories::f_Events(const std::set<std::string>& l_setIds) const {
    std::vector<std::string> l_vOut;
    std::copy_if(m_vOrder.begin(), m_vOrder.end(), std::back_inserter(l_vOut), [&](const std::string& l_strE) { return f_HasAll(l_strE, l_setIds); });
    return l_vOut;
}

Json f_WithCategory(const cEventCategories& l_oC, const Json& l_jHas, const std::string& l_strId, bool l_bOn) {
    std::set<std::string> l_setHas;
    std::vector<std::string> l_vUnknown;   // a word that is not in categories.json is kept, at the end
    for (const Json& l_jC : l_jHas) {
        if (!l_jC.is_string()) continue;
        const std::string l_strC = l_jC.get<std::string>();
        const sEventCategory* l_pC = l_oC.f_Category(l_strC);
        if (l_pC && l_pC->m_bHand) l_setHas.insert(l_strC);
        else if (l_strC != l_strId) l_vUnknown.push_back(l_strC);
    }
    if (l_bOn) {
        l_setHas.insert(l_strId);
        if (!l_setHas.count(g_pszMain)) l_setHas.insert(g_pszSide);
    } else l_setHas.erase(l_strId);
    Json l_jOut = Json::array();
    for (const sCategoryGroup& l_oG : l_oC.f_Groups()) for (const sEventCategory& l_oX : l_oG.m_vCategories) if (l_setHas.count(l_oX.m_strId)) l_jOut.push_back(l_oX.m_strId);
    for (const std::string& l_strU : l_vUnknown) l_jOut.push_back(l_strU);
    return l_jOut;
}

}  // namespace stage
