// actor_book.cpp -- see actor_book.h.
#include "actor_book.h"

#include "names/real_names.h"
#include "tower_names.h"

#include "field_keys.h"   // toms::field: every data field by its constant
#include "ultimate_names.h"
#include "game_names.h"   // toms::actor_do

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

using nlohmann::json;

glm::vec3 f_ReadVec3(const json& l_jO, const char* l_pszKey) {
    const auto l_itV = l_jO.find(l_pszKey);
    if (l_itV == l_jO.end() || !l_itV->is_array() || l_itV->size() != 3) return glm::vec3(0.0f);
    return {(*l_itV)[0].get<float>(), (*l_itV)[1].get<float>(), (*l_itV)[2].get<float>()};
}

double f_Tidy(float l_fV) { return std::round((double)l_fV * 10000.0) / 10000.0; }   // (0.1, not 0.10000000149)

void f_PutVec3(json& l_jO, const char* l_pszKey, const glm::vec3& l_v3V) {
    if (l_v3V != glm::vec3(0.0f)) l_jO[l_pszKey] = {f_Tidy(l_v3V.x), f_Tidy(l_v3V.y), f_Tidy(l_v3V.z)};
}

void f_PutText(json& l_jO, const char* l_pszKey, const std::string& l_strV) { if (!l_strV.empty()) l_jO[l_pszKey] = l_strV; }

// Every field, the base's under its own
json f_Whole(const json& l_jActors, const std::string& l_strName, int l_iDepth = 0) {
    const auto l_itA = l_jActors.find(l_strName);
    if (l_itA == l_jActors.end() || !l_itA->is_object() || l_iDepth > 6) return json::object();
    const std::string l_strBase = l_itA->value(field::g_pszBase, std::string());
    json l_jOut = l_strBase.empty() ? json::object() : f_Whole(l_jActors, l_strBase, l_iDepth + 1);
    for (const auto& [l_strKey, l_jV] : l_itA->items()) l_jOut[l_strKey] = l_jV;
    if (l_strBase.empty()) l_jOut.erase(field::g_pszBase);
    if (!l_itA->contains(field::g_pszReal)) l_jOut.erase(field::g_pszReal);   // (each actor's own: a base's is not its copies')
    return l_jOut;
}

sActorDef f_ReadDef(const std::string& l_strName, const json& l_jA) {
    sActorDef l_oD;
    l_oD.m_strName = l_strName;
    l_oD.m_strBase = l_jA.value(field::g_pszBase, std::string());
    l_oD.m_strModel = l_jA.value(field::g_pszModel, std::string());
    l_oD.m_strClips = l_jA.value(field::g_pszClips, std::string());
    l_oD.m_strMoreClips = l_jA.value(field::g_pszMoreClips, std::string());
    l_oD.m_strFxAt = l_jA.value(field::g_pszFxAt, std::string());
    l_oD.m_iBlendMs = std::max(0, l_jA.value(field::g_pszBlendMs, l_oD.m_iBlendMs));
    l_oD.m_fTurn = l_jA.value(field::g_pszTurn, 0.0f);
    l_oD.m_fScale = l_jA.value(field::g_pszScale, 1.0f);
    l_oD.m_vLoops = l_jA.value(field::g_pszLoops, std::vector<std::string>());
    l_oD.m_mapAliases = l_jA.value(field::g_pszAliases, std::map<std::string, std::string>());
    l_oD.m_mapHitMs = l_jA.value(field::g_pszHitMs, std::map<std::string, int>());
    l_oD.m_mapStepM = l_jA.value(field::g_pszStepM, std::map<std::string, float>());
    l_oD.m_mapPace = l_jA.value(field::g_pszPace, std::map<std::string, float>());
    l_oD.m_iFadeMs = std::max(0, l_jA.value(field::g_pszFadeMs, 0));
    l_oD.m_iSmooth = std::clamp(l_jA.value(field::g_pszSmooth, 0), 0, 2);
    l_oD.m_fRim = std::max(0.0f, l_jA.value(field::g_pszRim, 0.0f));
    l_oD.m_fSoft = std::clamp(l_jA.value(field::g_pszSoft, 0.0f), 0.0f, 1.0f);
    l_oD.m_fShine = std::clamp(l_jA.value(field::g_pszShine, 0.0f), 0.0f, 4.0f);
    l_oD.m_fTall = std::clamp(l_jA.value(field::g_pszTall, 1.0f), 0.2f, 5.0f);
    l_oD.m_fSkin = std::clamp(l_jA.value(field::g_pszSkin, 0.0f), 0.0f, 1.0f);
    l_oD.m_fWet = std::clamp(l_jA.value(field::g_pszWet, 0.0f), 0.0f, 1.0f);
    l_oD.m_strReal = l_jA.value(field::g_pszReal, std::string());
    for (const json& l_jT : l_jA.value(field::g_pszAttach, json::array())) {
        sActorAttach l_oT;
        l_oT.m_strName = l_jT.value(field::g_pszName, std::string());
        l_oT.m_strModel = l_jT.value(field::g_pszModel, std::string());
        l_oT.m_strClips = l_jT.value(field::g_pszClips, std::string());
        l_oT.m_strBone = l_jT.value(field::g_pszBone, std::string());
        l_oT.m_v3At = f_ReadVec3(l_jT, field::g_pszAt);
        l_oT.m_v3Turn = f_ReadVec3(l_jT, field::g_pszTurn);
        l_oT.m_fScale = l_jT.value(field::g_pszScale, 1.0f);
        l_oD.m_vAttach.push_back(l_oT);
    }
    const json l_jEvents = l_jA.value(field::g_pszEvents, json::object());
    for (const auto& [l_strClip, l_jList] : l_jEvents.items()) {
        std::vector<sActorEvent>& l_vE = l_oD.m_mapEvents[l_strClip];
        for (const json& l_jE : l_jList) {
            sActorEvent l_oE;
            l_oE.m_iMs = std::max(0, l_jE.value(field::g_pszMs, 0));
            l_oE.m_strDo = l_jE.value(field::g_pszDo, std::string());
            l_oE.m_strName = l_jE.value(field::g_pszName, std::string());
            l_oE.m_strOn = l_jE.value(field::g_pszOn, std::string());
            l_oE.m_v3At = f_ReadVec3(l_jE, field::g_pszAt);
            l_oE.m_fScale = l_jE.value(field::g_pszScale, 1.0f);
            l_oE.m_fTurn = l_jE.value(field::g_pszTurn, 0.0f);
            l_oE.m_bFollow = l_jE.value(field::g_pszFollow, false);
            l_vE.push_back(l_oE);
        }
        std::stable_sort(l_vE.begin(), l_vE.end(), [](const sActorEvent& l_oA, const sActorEvent& l_oB) { return l_oA.m_iMs < l_oB.m_iMs; });
    }
    const json l_jS = l_jA.value(field::g_pszShot, json::object());
    sActorShot& l_oS = l_oD.m_oShot;
    l_oS.m_strModel = l_jS.value(field::g_pszModel, std::string());
    l_oS.m_strOn = l_jS.value(field::g_pszOn, std::string());
    l_oS.m_strToward = l_jS.value(field::g_pszToward, std::string());
    l_oS.m_v3At = f_ReadVec3(l_jS, field::g_pszAt);
    l_oS.m_fScale = l_jS.value(field::g_pszScale, 1.0f);
    l_oS.m_iFlightMs = std::max(1, l_jS.value(field::g_pszFlightMs, l_oS.m_iFlightMs));
    l_oS.m_fSpeed = l_jS.value(field::g_pszSpeed, 0.0f);
    l_oS.m_iFlightMostMs = l_jS.value(field::g_pszFlightMostMs, 0);
    l_oS.m_iStickMs = l_jS.value(field::g_pszStickMs, 0);
    l_oS.m_fArc = l_jS.value(field::g_pszArc, 0.0f);
    l_oS.m_strTrailFx = l_jS.value(field::g_pszTrailFx, std::string());
    l_oS.m_iTrailEveryMs = std::max(5, l_jS.value(field::g_pszTrailEveryMs, l_oS.m_iTrailEveryMs));
    l_oS.m_strHitFx = l_jS.value(field::g_pszHitFx, std::string());
    l_oS.m_strHitSound = l_jS.value(field::g_pszHitSound, std::string());
    return l_oD;
}

json f_WriteDef(const sActorDef& l_oD) {
    json l_jA = json::object();
    f_PutText(l_jA, field::g_pszModel, l_oD.m_strModel);
    f_PutText(l_jA, field::g_pszClips, l_oD.m_strClips);
    f_PutText(l_jA, field::g_pszMoreClips, l_oD.m_strMoreClips);
    f_PutText(l_jA, field::g_pszFxAt, l_oD.m_strFxAt);
    l_jA[field::g_pszBlendMs] = l_oD.m_iBlendMs;
    l_jA[field::g_pszTurn] = f_Tidy(l_oD.m_fTurn);
    l_jA[field::g_pszScale] = f_Tidy(l_oD.m_fScale);
    l_jA[field::g_pszLoops] = l_oD.m_vLoops;
    l_jA[field::g_pszAliases] = l_oD.m_mapAliases;
    l_jA[field::g_pszHitMs] = l_oD.m_mapHitMs;
    l_jA[field::g_pszStepM] = json::object();
    for (const auto& [l_strClip, l_fM] : l_oD.m_mapStepM) l_jA[field::g_pszStepM][l_strClip] = f_Tidy(l_fM);
    l_jA[field::g_pszPace] = json::object();
    for (const auto& [l_strClip, l_fPace] : l_oD.m_mapPace) l_jA[field::g_pszPace][l_strClip] = f_Tidy(l_fPace);
    l_jA[field::g_pszFadeMs] = l_oD.m_iFadeMs;
    l_jA[field::g_pszSmooth] = l_oD.m_iSmooth;
    l_jA[field::g_pszRim] = f_Tidy(l_oD.m_fRim);
    l_jA[field::g_pszSoft] = f_Tidy(l_oD.m_fSoft);
    l_jA[field::g_pszShine] = f_Tidy(l_oD.m_fShine);
    l_jA[field::g_pszTall] = f_Tidy(l_oD.m_fTall);
    l_jA[field::g_pszSkin] = f_Tidy(l_oD.m_fSkin);
    l_jA[field::g_pszWet] = f_Tidy(l_oD.m_fWet);
    f_PutText(l_jA, field::g_pszReal, l_oD.m_strReal);
    l_jA[field::g_pszAttach] = json::array();
    for (const sActorAttach& l_oT : l_oD.m_vAttach) {
        json l_jT = {{field::g_pszName, l_oT.m_strName}, {field::g_pszModel, l_oT.m_strModel}, {field::g_pszBone, l_oT.m_strBone}};
        f_PutText(l_jT, field::g_pszClips, l_oT.m_strClips);
        f_PutVec3(l_jT, field::g_pszAt, l_oT.m_v3At);
        f_PutVec3(l_jT, field::g_pszTurn, l_oT.m_v3Turn);
        if (l_oT.m_fScale != 1.0f) l_jT[field::g_pszScale] = f_Tidy(l_oT.m_fScale);
        l_jA[field::g_pszAttach].push_back(l_jT);
    }
    l_jA[field::g_pszEvents] = json::object();
    for (const auto& [l_strClip, l_vE] : l_oD.m_mapEvents) {
        if (l_vE.empty()) continue;
        json l_jList = json::array();
        for (const sActorEvent& l_oE : l_vE) {
            json l_jE = {{field::g_pszMs, l_oE.m_iMs}, {field::g_pszDo, l_oE.m_strDo}};
            f_PutText(l_jE, field::g_pszName, l_oE.m_strName);
            f_PutText(l_jE, field::g_pszOn, l_oE.m_strOn);
            f_PutVec3(l_jE, field::g_pszAt, l_oE.m_v3At);
            if (l_oE.m_fScale != 1.0f) l_jE[field::g_pszScale] = f_Tidy(l_oE.m_fScale);
            if (l_oE.m_fTurn != 0.0f) l_jE[field::g_pszTurn] = f_Tidy(l_oE.m_fTurn);
            if (l_oE.m_bFollow) l_jE[field::g_pszFollow] = true;
            l_jList.push_back(l_jE);
        }
        l_jA[field::g_pszEvents][l_strClip] = l_jList;
    }
    const sActorShot& l_oS = l_oD.m_oShot;
    if (!l_oS.m_strModel.empty()) {
        json l_jS = {{field::g_pszModel, l_oS.m_strModel}, {field::g_pszOn, l_oS.m_strOn}, {field::g_pszToward, l_oS.m_strToward}, {field::g_pszFlightMs, l_oS.m_iFlightMs}};
        f_PutVec3(l_jS, field::g_pszAt, l_oS.m_v3At);
        if (l_oS.m_fScale != 1.0f) l_jS[field::g_pszScale] = f_Tidy(l_oS.m_fScale);
        if (l_oS.m_fSpeed != 0.0f) l_jS[field::g_pszSpeed] = f_Tidy(l_oS.m_fSpeed);
        if (l_oS.m_iFlightMostMs != 0) l_jS[field::g_pszFlightMostMs] = l_oS.m_iFlightMostMs;
        if (l_oS.m_iStickMs != 0) l_jS[field::g_pszStickMs] = l_oS.m_iStickMs;
        if (l_oS.m_fArc != 0.0f) l_jS[field::g_pszArc] = f_Tidy(l_oS.m_fArc);
        f_PutText(l_jS, field::g_pszTrailFx, l_oS.m_strTrailFx);
        if (!l_oS.m_strTrailFx.empty()) l_jS[field::g_pszTrailEveryMs] = l_oS.m_iTrailEveryMs;
        f_PutText(l_jS, field::g_pszHitFx, l_oS.m_strHitFx);
        f_PutText(l_jS, field::g_pszHitSound, l_oS.m_strHitSound);
        l_jA[field::g_pszShot] = l_jS;
    }
    return l_jA;
}

}  // namespace

bool sActorDef::f_Loops(const std::string& l_strClip) const { return std::find(m_vLoops.begin(), m_vLoops.end(), l_strClip) != m_vLoops.end(); }

int sActorDef::f_HitMs(const std::string& l_strClip) const {
    const auto l_itH = m_mapHitMs.find(l_strClip);
    return l_itH == m_mapHitMs.end() ? -1 : l_itH->second;
}

bool sActorDef::f_HasEvent(const std::string& l_strClip, const std::string& l_strName) const {
    const auto l_itE = m_mapEvents.find(l_strClip);
    if (l_itE == m_mapEvents.end()) return false;
    for (const sActorEvent& l_oE : l_itE->second) if (l_oE.m_strName == l_strName) return true;
    return false;
}

std::vector<std::string> sActorDef::f_Files() const {
    std::vector<std::string> l_vOut;
    auto l_fnAdd = [&](const std::string& l_strF) { if (!l_strF.empty() && std::find(l_vOut.begin(), l_vOut.end(), l_strF) == l_vOut.end()) l_vOut.push_back(l_strF); };
    l_fnAdd(m_strModel);
    l_fnAdd(m_strClips);
    l_fnAdd(m_strMoreClips);
    for (const sActorAttach& l_oT : m_vAttach) { l_fnAdd(l_oT.m_strModel); l_fnAdd(l_oT.m_strClips); }
    l_fnAdd(m_oShot.m_strModel);
    return l_vOut;
}

bool cActorBook::f_Load(const json& l_jFile, std::string* l_pError) {
    m_jFile = json::object();
    m_mapActors.clear();
    if (!l_jFile.is_object() || !l_jFile.contains(field::g_pszActors)) {
        if (l_pError) *l_pError = "no \"actors\"";
        return false;
    }
    try {
        const json& l_jActors = l_jFile[field::g_pszActors];
        for (const auto& [l_strName, l_jA] : l_jActors.items()) m_mapActors[l_strName] = f_ReadDef(l_strName, f_Whole(l_jActors, l_strName));
    } catch (const std::exception& l_oE) {
        if (l_pError) *l_pError = l_oE.what();
        m_mapActors.clear();
        return false;
    }
    m_jFile = l_jFile;
    return true;
}

const sActorDef* cActorBook::f_Find(const std::string& l_strActor) const {
    const auto l_itA = m_mapActors.find(l_strActor);
    return l_itA == m_mapActors.end() ? nullptr : &l_itA->second;
}

const sActorDef* cActorBook::f_Find(const std::string& l_strActor, bool l_bReal) const {
    const sActorDef* l_pDef = f_Find(l_strActor);
    const sActorDef* l_pReal = l_bReal && l_pDef && !l_pDef->m_strReal.empty() ? f_Find(l_pDef->m_strReal) : nullptr;
    return l_pReal ? l_pReal : l_pDef;
}

std::vector<std::string> cActorBook::f_Names() const {
    std::vector<std::string> l_vOut;
    for (const auto& l_pairA : m_mapActors) l_vOut.push_back(l_pairA.first);
    return l_vOut;
}

std::string cActorBook::f_Hero(const std::string& l_strWeapon, bool l_bWalk, const std::string& l_strStory) const {
    if (const auto l_itS = m_jFile.find(field::g_pszHeroOfStory); !l_strStory.empty() && l_itS != m_jFile.end() && l_itS->contains(l_strStory)) {
        const json l_jIn = (*l_itS)[l_strStory].value(l_strWeapon.empty() ? std::string(field::g_pszUnarmed) : l_strWeapon, json::object());
        if (const std::string l_strActor = l_jIn.value(l_bWalk ? field::g_pszWalk : field::g_pszBattle, std::string()); !l_strActor.empty()) return l_strActor;
    }
    const auto l_itH = m_jFile.find(field::g_pszHero);
    const std::string l_strKey = l_strWeapon.empty() ? std::string(field::g_pszUnarmed) : l_strWeapon;
    if (l_itH == m_jFile.end() || !l_itH->contains(l_strKey)) return std::string();
    return (*l_itH)[l_strKey].value(l_bWalk ? field::g_pszWalk : field::g_pszBattle, std::string());
}

std::string cActorBook::f_Monster(const std::string& l_strMonster, const std::string& l_strHeroWeapon) const {
    const auto l_itM = m_jFile.find(field::g_pszMonsters);
    if (l_itM == m_jFile.end() || !l_itM->contains(l_strMonster)) return std::string();
    const json& l_jWho = (*l_itM)[l_strMonster];
    if (!l_jWho.is_object()) return l_jWho.get<std::string>();
    return l_jWho.value(l_strHeroWeapon, l_jWho.value(field::g_pszUnarmed, std::string()));
}

namespace {

// The fields in the order a reader wants them; the others (weapons, clips, actors) by name
std::vector<std::string> f_KeysInOrder(const json& l_jO) {
    static const std::vector<std::string> l_vFirst = {"_comment", field::g_pszHero, field::g_pszHeroOfStory, field::g_pszMonsters, field::g_pszActors, field::g_pszBattle, field::g_pszWalk,   // name-ok
        field::g_pszBase, field::g_pszMs, field::g_pszDo, field::g_pszName, field::g_pszModel, field::g_pszSmooth, field::g_pszRim, field::g_pszSoft, field::g_pszClips, field::g_pszBone, field::g_pszOn, field::g_pszToward,
        field::g_pszAt, field::g_pszTurn, field::g_pszScale, field::g_pszFollow, field::g_pszFxAt, field::g_pszBlendMs, field::g_pszFadeMs, field::g_pszLoops,
        field::g_pszAliases, field::g_pszHitMs, field::g_pszStepM, field::g_pszPace, field::g_pszAttach, field::g_pszEvents, field::g_pszShot, field::g_pszFlightMs, field::g_pszArc};
    std::vector<std::string> l_vOut;
    for (const std::string& l_strK : l_vFirst) if (l_jO.contains(l_strK)) l_vOut.push_back(l_strK);
    for (const auto& l_oI : l_jO.items()) if (std::find(l_vFirst.begin(), l_vFirst.end(), l_oI.key()) == l_vFirst.end()) l_vOut.push_back(l_oI.key());
    return l_vOut;
}

// Short things on one line, below the first two levels; the rest a line each
std::string f_Laid(const json& l_jV, int l_iDepth) {
    if (!l_jV.is_structured()) return l_jV.dump();
    const char l_cOpen = l_jV.is_object() ? '{' : '[', l_cClose = l_jV.is_object() ? '}' : ']';
    std::vector<std::string> l_vParts;
    size_t l_nLong = 0;
    bool l_bFlat = true;
    if (l_jV.is_object()) for (const std::string& l_strK : f_KeysInOrder(l_jV)) l_vParts.push_back(json(l_strK).dump() + ": " + f_Laid(l_jV[l_strK], l_iDepth + 1));
    else for (const json& l_jI : l_jV) l_vParts.push_back(f_Laid(l_jI, l_iDepth + 1));
    for (const std::string& l_strP : l_vParts) { l_nLong += l_strP.size() + 2; l_bFlat = l_bFlat && l_strP.find('\n') == std::string::npos; }
    const bool l_bLine = l_vParts.empty() || (l_iDepth >= 2 && l_bFlat && l_nLong < 160);
    std::string l_strOut(1, l_cOpen);
    for (size_t l_nI = 0; l_nI < l_vParts.size(); l_nI++) {
        if (l_nI) l_strOut += l_bLine ? ", " : ",";
        if (!l_bLine) l_strOut += "\n" + std::string((size_t)l_iDepth + 1, ' ');
        l_strOut += l_vParts[l_nI];
    }
    if (!l_bLine) l_strOut += "\n" + std::string((size_t)l_iDepth, ' ');
    return l_strOut + l_cClose;
}

}  // namespace

std::string cActorBook::f_Text() const { return f_Laid(m_jFile, 0) + "\n"; }

void cActorBook::f_Set(const sActorDef& l_oDef) {
    json& l_jActors = m_jFile[field::g_pszActors];
    json l_jNew = f_WriteDef(l_oDef);
    if (!l_oDef.m_strBase.empty()) {
        const json l_jBase = f_WriteDef(f_ReadDef(l_oDef.m_strBase, f_Whole(l_jActors, l_oDef.m_strBase)));
        for (auto l_itF = l_jNew.begin(); l_itF != l_jNew.end();) l_itF = l_jBase.contains(l_itF.key()) && l_jBase[l_itF.key()] == l_itF.value() ? l_jNew.erase(l_itF) : std::next(l_itF);
        l_jNew[field::g_pszBase] = l_oDef.m_strBase;
    }
    l_jActors[l_oDef.m_strName] = l_jNew;
    for (const auto& l_pairA : std::map<std::string, sActorDef>(m_mapActors))   // (the ones it is the base of change with it)
        m_mapActors[l_pairA.first] = f_ReadDef(l_pairA.first, f_Whole(l_jActors, l_pairA.first));
    m_mapActors[l_oDef.m_strName] = f_ReadDef(l_oDef.m_strName, f_Whole(l_jActors, l_oDef.m_strName));
}

}  // namespace toms
