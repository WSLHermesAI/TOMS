// scene_book.cpp -- see scene_book.h.
#include "scene_book.h"

#include "cinema_names.h"
#include "field_keys.h"
#include "game_names.h"

#include <algorithm>
#include <iterator>

namespace toms {
namespace {

constexpr eSceneTrack g_arrTracks[] = {eSceneTrack::Camera, eSceneTrack::Actor, eSceneTrack::Words, eSceneTrack::Effect, eSceneTrack::Sound, eSceneTrack::Story};
constexpr const char* g_arrEndNames[] = {cinema_end::g_pszTime, cinema_end::g_pszPress, cinema_end::g_pszChoice, cinema_end::g_pszPlay, cinema_end::g_pszFight};

nlohmann::json f_ListOf(const nlohmann::json& l_jIn, const char* l_pszField) {
    const auto l_itL = l_jIn.is_object() ? l_jIn.find(l_pszField) : l_jIn.end();
    return l_jIn.is_object() && l_itL != l_jIn.end() && l_itL->is_array() ? *l_itL : nlohmann::json::array();
}

std::string f_Word(const nlohmann::json& l_jIn, const char* l_pszField) {
    const auto l_itF = l_jIn.is_object() ? l_jIn.find(l_pszField) : l_jIn.end();
    return l_jIn.is_object() && l_itF != l_jIn.end() && l_itF->is_string() ? l_itF->get<std::string>() : std::string();
}

int f_At(const nlohmann::json& l_jCue) {
    const auto l_itA = l_jCue.find(field::g_pszAt);
    return l_itA != l_jCue.end() && l_itA->is_number() ? std::max(0, l_itA->get<int>()) : 0;
}

template <typename F> void f_EachStory(const nlohmann::json& l_jStep, F l_fnDo) {   // every place of a step with story actions
    l_fnDo(f_ListOf(l_jStep, field::g_pszStory));
    for (const auto& l_jC : f_ListOf(l_jStep, field::g_pszChoices)) l_fnDo(f_ListOf(l_jC, field::g_pszStory));
    for (const char* l_pszB : {field::g_pszGood, field::g_pszLate}) if (l_jStep.contains(l_pszB)) l_fnDo(f_ListOf(l_jStep[l_pszB], field::g_pszStory));
}

}  // namespace

int sScene::f_Step(const std::string& l_strId) const {
    for (size_t l_nI = 0; l_nI < m_vSteps.size(); l_nI++) if (m_vSteps[l_nI].m_strId == l_strId) return (int)l_nI;
    return -1;
}

int sScene::f_Again() const {
    for (size_t l_nI = 0; l_nI < m_vSteps.size(); l_nI++) if (m_vSteps[l_nI].m_bAgain) return (int)l_nI;
    return 0;
}

const char* cSceneBook::f_TrackField(eSceneTrack l_eTrack) {
    switch (l_eTrack) {
        case eSceneTrack::Camera: return field::g_pszCamera;
        case eSceneTrack::Actor:  return field::g_pszActors;
        case eSceneTrack::Words:  return field::g_pszWords;
        case eSceneTrack::Effect: return field::g_pszEffects;
        case eSceneTrack::Sound:  return field::g_pszSounds;
        default:                  return field::g_pszStory;
    }
}

int cSceneBook::f_CueMs(eSceneTrack l_eTrack, const nlohmann::json& l_jCue) {
    if (const auto l_itM = l_jCue.find(field::g_pszMs); l_itM != l_jCue.end() && l_itM->is_number()) return std::max(0, l_itM->get<int>());
    if (l_eTrack == eSceneTrack::Camera) return l_jCue.value(field::g_pszCut, false) ? 0 : 1200;
    if (l_eTrack == eSceneTrack::Words) return 1200;
    if (l_eTrack == eSceneTrack::Effect) return 500;
    return 0;
}

sScene cSceneBook::f_Read(const nlohmann::json& l_jFile) {
    sScene l_oS;
    if (!l_jFile.is_object()) return l_oS;
    l_oS.m_strId = f_Word(l_jFile, field::g_pszId);
    l_oS.m_strPlace = f_Word(l_jFile, field::g_pszPlace);
    l_oS.m_jTitle = l_jFile.value(field::g_pszTitle, nlohmann::json());
    l_oS.m_jCast = l_jFile.value(field::g_pszCast, nlohmann::json::object());
    l_oS.m_jMarks = l_jFile.value(field::g_pszMarks, nlohmann::json::object());
    for (const nlohmann::json& l_jS : f_ListOf(l_jFile, field::g_pszSteps)) {
        if (!l_jS.is_object()) continue;
        sSceneStep l_oT;
        l_oT.m_strId = f_Word(l_jS, field::g_pszId);
        l_oT.m_strNext = f_Word(l_jS, field::g_pszNext);
        const std::string l_strEnd = f_Word(l_jS, field::g_pszEnd);
        for (size_t l_nI = 0; l_nI < std::size(g_arrEndNames); l_nI++) if (l_strEnd == g_arrEndNames[l_nI]) l_oT.m_eEnd = (eSceneEnd)l_nI;
        l_oT.m_bFloor = f_Word(l_jS, field::g_pszPlace) == cinema_word::g_pszFloor;
        l_oT.m_bAgain = l_jS.value(field::g_pszAgain, false);
        l_oT.m_iLengthMs = std::max(0, l_jS.value(field::g_pszMs, 0));
        for (eSceneTrack l_eT : g_arrTracks)
            for (const nlohmann::json& l_jC : f_ListOf(l_jS, f_TrackField(l_eT))) {
                if (!l_jC.is_object()) continue;
                l_oT.m_vCues.push_back({f_At(l_jC), l_eT, l_jC});
                l_oT.m_iLengthMs = std::max(l_oT.m_iLengthMs, f_At(l_jC) + f_CueMs(l_eT, l_jC));
            }
        std::stable_sort(l_oT.m_vCues.begin(), l_oT.m_vCues.end(), [](const sSceneCue& l_oA, const sSceneCue& l_oB) { return l_oA.m_iAtMs < l_oB.m_iAtMs; });
        l_oT.m_jData = l_jS;
        l_oS.m_vSteps.push_back(std::move(l_oT));
    }
    return l_oS;
}

nlohmann::json cSceneBook::f_ForNow(nlohmann::json l_jFile, const std::function<bool(const nlohmann::json&)>& l_fnHolds) {
    auto l_fnKeep = [&](nlohmann::json& l_jList) {
        nlohmann::json l_jOut = nlohmann::json::array();
        for (nlohmann::json& l_jE : l_jList) if (!l_jE.is_object() || !l_jE.contains(field::g_pszRequires) || l_fnHolds(l_jE[field::g_pszRequires])) l_jOut.push_back(std::move(l_jE));
        l_jList = std::move(l_jOut);
    };
    if (!l_jFile.is_object() || !l_jFile.contains(field::g_pszSteps) || !l_jFile[field::g_pszSteps].is_array()) return l_jFile;
    l_fnKeep(l_jFile[field::g_pszSteps]);
    for (nlohmann::json& l_jS : l_jFile[field::g_pszSteps])
        if (l_jS.is_object() && l_jS.contains(field::g_pszChoices) && l_jS[field::g_pszChoices].is_array()) l_fnKeep(l_jS[field::g_pszChoices]);
    return l_jFile;
}

nlohmann::json cSceneBook::f_ActionIn(const nlohmann::json& l_jActions) {
    if (!l_jActions.is_array()) return nlohmann::json();
    for (const auto& l_jA : l_jActions)
        if (l_jA.is_object() && l_jA.value(toms::field::g_pszType, std::string()) == toms::story_action::g_pszCinematic) return l_jA;
    return nlohmann::json();
}

nlohmann::json cSceneBook::f_Uses(const nlohmann::json& l_jFile) {
    std::set<std::string> l_setActors, l_setPlaces, l_setEffects, l_setSounds, l_setMusic, l_setMonsters;
    auto l_fnAdd = [](std::set<std::string>& l_setTo, const std::string& l_strName) { if (!l_strName.empty() && l_strName != cinema_word::g_pszHero) l_setTo.insert(l_strName); };
    if (l_jFile.is_object()) {
        l_fnAdd(l_setPlaces, f_Word(l_jFile, field::g_pszPlace));
        for (const auto& l_jC : l_jFile.value(field::g_pszCast, nlohmann::json::object())) l_fnAdd(l_setActors, f_Word(l_jC, field::g_pszActor));
        for (const auto& l_jS : f_ListOf(l_jFile, field::g_pszSteps)) {
            for (const auto& l_jE : f_ListOf(l_jS, field::g_pszEffects)) l_fnAdd(l_setEffects, f_Word(l_jE, field::g_pszFx));
            for (const auto& l_jE : f_ListOf(l_jS, field::g_pszSounds)) { l_fnAdd(l_setSounds, f_Word(l_jE, field::g_pszSound)); l_fnAdd(l_setMusic, f_Word(l_jE, field::g_pszMusic)); }
            for (const auto& l_jM : f_ListOf(l_jS, field::g_pszMonsters)) l_fnAdd(l_setMonsters, l_jM.is_string() ? l_jM.get<std::string>() : f_Word(l_jM, field::g_pszEnemy));
        }
    }
    return {{field::g_pszActors, l_setActors}, {field::g_pszPlaces, l_setPlaces}, {field::g_pszEffects, l_setEffects},
            {field::g_pszSounds, l_setSounds}, {field::g_pszMusic, l_setMusic}, {field::g_pszMonsters, l_setMonsters}};
}

std::vector<std::string> cSceneBook::f_Problems(const nlohmann::json& l_jFile, const sSceneCatalog& l_oCat) {
    std::vector<std::string> l_vOut;
    if (!l_jFile.is_object()) return {"not a scene"};
    const sScene l_oS = f_Read(l_jFile);
    auto l_fnSay = [&](const std::string& l_strWhere, const std::string& l_strWhat) { l_vOut.push_back(l_strWhere + ": " + l_strWhat); };
    if (l_oS.m_strId.empty()) l_fnSay("scene", "no id");
    if (l_oS.m_vSteps.empty()) l_fnSay("scene", "no steps");
    auto l_fnText = [&](const std::string& l_strWhere, const nlohmann::json& l_jT) {
        for (const char* l_pszLang : {"zh_TW", "en"}) if (f_Word(l_jT, l_pszLang).empty()) l_fnSay(l_strWhere, std::string("no text in ") + l_pszLang);
    };
    l_fnText(field::g_pszTitle, l_oS.m_jTitle);
    auto l_fnKnown = [&](const char* l_pszKind, const std::set<std::string>& l_setHave) {
        const nlohmann::json l_jUsed = f_Uses(l_jFile)[l_pszKind];
        if (!l_setHave.empty()) for (const auto& l_jN : l_jUsed) if (!l_setHave.count(l_jN.get<std::string>())) l_fnSay(l_pszKind, "there is no \"" + l_jN.get<std::string>() + "\"");
    };
    l_fnKnown(field::g_pszActors, l_oCat.m_setActors);
    l_fnKnown(field::g_pszPlaces, l_oCat.m_setPlaces);
    l_fnKnown(field::g_pszEffects, l_oCat.m_setEffects);
    l_fnKnown(field::g_pszSounds, l_oCat.m_setSounds);
    l_fnKnown(field::g_pszMusic, l_oCat.m_setSounds);
    l_fnKnown(field::g_pszMonsters, l_oCat.m_setMonsters);
    auto l_fnSpot = [&](const std::string& l_strWhere, const std::string& l_strName) {   // a person of the cast or a mark
        if (!l_strName.empty() && !l_oS.m_jCast.contains(l_strName) && !l_oS.m_jMarks.contains(l_strName)) l_fnSay(l_strWhere, "nobody and no mark is called \"" + l_strName + "\"");
    };
    for (const auto& [l_strWho, l_jC] : l_oS.m_jCast.items()) l_fnSpot("cast " + l_strWho, f_Word(l_jC, field::g_pszAt));
    auto l_fnOne = [](const std::string& l_strWord, const char* const* l_pBegin, const char* const* l_pEnd) { return std::find(l_pBegin, l_pEnd, l_strWord) != l_pEnd; };
    std::set<std::string> l_setIds;
    for (const sSceneStep& l_oT : l_oS.m_vSteps) {
        const std::string l_strAt = "step " + (l_oT.m_strId.empty() ? std::string("?") : l_oT.m_strId);
        if (l_oT.m_strId.empty() || !l_setIds.insert(l_oT.m_strId).second) l_fnSay(l_strAt, "each step needs a name of its own");
        auto l_fnNext = [&](const nlohmann::json& l_jFrom) {
            const std::string l_strN = f_Word(l_jFrom, field::g_pszNext);
            if (!l_strN.empty() && l_strN != cinema_word::g_pszEnd && l_oS.f_Step(l_strN) < 0) l_fnSay(l_strAt, "goes on to \"" + l_strN + "\", which is no step");
        };
        l_fnNext(l_oT.m_jData);
        const std::string l_strEnd = f_Word(l_oT.m_jData, field::g_pszEnd);
        if (!l_strEnd.empty() && !l_fnOne(l_strEnd, std::begin(cinema_end::g_arrAll), std::end(cinema_end::g_arrAll))) l_fnSay(l_strAt, "it cannot end by \"" + l_strEnd + "\"");
        if (l_oT.m_eEnd == eSceneEnd::Choice && f_ListOf(l_oT.m_jData, field::g_pszChoices).empty()) l_fnSay(l_strAt, "a choice without answers");
        if (l_oT.m_eEnd == eSceneEnd::Fight && f_ListOf(l_oT.m_jData, field::g_pszMonsters).empty()) l_fnSay(l_strAt, "a fight without monsters");
        for (const auto& l_jC : f_ListOf(l_oT.m_jData, field::g_pszChoices)) { l_fnNext(l_jC); l_fnText(l_strAt + ", an answer", l_jC.value(field::g_pszLabel, nlohmann::json())); }
        for (const char* l_pszB : {field::g_pszGood, field::g_pszLate}) if (l_oT.m_jData.contains(l_pszB)) l_fnNext(l_oT.m_jData[l_pszB]);
        for (const sSceneCue& l_oC : l_oT.m_vCues) {
            const std::string l_strWhere = l_strAt + ", " + f_TrackField(l_oC.m_eTrack) + " at " + std::to_string(l_oC.m_iAtMs);
            const std::string l_strWho = f_Word(l_oC.m_jData, field::g_pszWho);
            if (l_oC.m_eTrack == eSceneTrack::Camera) {
                const std::string l_strShot = f_Word(l_oC.m_jData, field::g_pszShot);
                if (!l_strShot.empty() && !l_fnOne(l_strShot, std::begin(cinema_shot::g_arrAll), std::end(cinema_shot::g_arrAll))) l_fnSay(l_strWhere, "there is no shot \"" + l_strShot + "\"");
                for (const auto& l_jO : f_ListOf(l_oC.m_jData, field::g_pszOf)) if (l_jO.is_string()) l_fnSpot(l_strWhere, l_jO.get<std::string>());
            } else if (l_oC.m_eTrack == eSceneTrack::Actor) {
                if (!l_oS.m_jCast.contains(l_strWho)) l_fnSay(l_strWhere, "\"" + l_strWho + "\" is not in the cast");
                if (!l_fnOne(f_Word(l_oC.m_jData, field::g_pszDo), std::begin(cinema_do::g_arrAll), std::end(cinema_do::g_arrAll))) l_fnSay(l_strWhere, "nobody can do \"" + f_Word(l_oC.m_jData, field::g_pszDo) + "\"");
                l_fnSpot(l_strWhere, f_Word(l_oC.m_jData, field::g_pszTo));
            } else if (l_oC.m_eTrack == eSceneTrack::Words) {
                if (!l_strWho.empty() && !l_oS.m_jCast.contains(l_strWho)) l_fnSay(l_strWhere, "\"" + l_strWho + "\" is not in the cast");
                l_fnText(l_strWhere, l_oC.m_jData.value(field::g_pszText, nlohmann::json()));
            } else if (l_oC.m_eTrack == eSceneTrack::Effect) l_fnSpot(l_strWhere, f_Word(l_oC.m_jData, field::g_pszOn));
        }
        f_EachStory(l_oT.m_jData, [&](const nlohmann::json& l_jList) { for (const auto& l_jA : l_jList) if (f_Word(l_jA, field::g_pszType).empty()) l_fnSay(l_strAt, "a story action without a type"); });
    }
    if (l_jFile.value(field::g_pszUses, nlohmann::json()) != f_Uses(l_jFile)) l_fnSay("uses", "not up to date (save the scene in the Cinematic Editor)");
    return l_vOut;
}

}  // namespace toms
