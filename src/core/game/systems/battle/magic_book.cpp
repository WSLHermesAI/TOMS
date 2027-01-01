// magic_book.cpp -- see magic_book.h.
#include "magic_book.h"
#include "guard_names.h"

#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_names.h"

#include <algorithm>
#include <cmath>

namespace toms {

namespace {

void f_Range(const nlohmann::json& l_jV, int& l_iMin, int& l_iMax) {
    if (l_jV.is_array() && l_jV.size() == 2 && l_jV[0].is_number() && l_jV[1].is_number()) {
        l_iMin = std::max(0, l_jV[0].get<int>());
        l_iMax = std::max(l_iMin, l_jV[1].get<int>());
    } else if (l_jV.is_number()) {
        l_iMin = l_iMax = std::max(0, l_jV.get<int>());
    }
}

int f_Lerp(int l_iMin, int l_iMax, float l_fRoll) {
    return l_iMin + (int)std::floor((float)(l_iMax - l_iMin + 1) * std::clamp(l_fRoll, 0.0f, 0.9999f));
}

}  // namespace

void cMagicBook::f_Load(const nlohmann::json& l_jJ) {
    *this = cMagicBook{};
    if (!l_jJ.is_object()) return;
    namespace f = toms::field;
    const nlohmann::json l_jHero = l_jJ.value(f::g_pszHero, nlohmann::json::object());
    m_oRules.m_iStartMaxMp = std::max(0, l_jHero.value(f::g_pszStartMaxMp, m_oRules.m_iStartMaxMp));
    m_oRules.m_iMpPerLevel = std::max(0, l_jHero.value(f::g_pszPerLevel, m_oRules.m_iMpPerLevel));
    const nlohmann::json l_jWalk = l_jHero.value(f::g_pszWalkRegen, nlohmann::json::object());
    m_oRules.m_iWalkSteps = std::max(1, l_jWalk.value(f::g_pszSteps, m_oRules.m_iWalkSteps));
    m_oRules.m_iWalkMp = std::max(0, l_jWalk.value(f::g_pszMp, m_oRules.m_iWalkMp));
    if (l_jWalk.contains(f::g_pszWeapons) && l_jWalk[f::g_pszWeapons].is_array())
        for (const auto& l_jW : l_jWalk[f::g_pszWeapons]) if (l_jW.is_string()) m_oRules.m_vWalkWeapons.push_back(l_jW.get<std::string>());
    m_oRules.m_bLevelUpRefill = l_jHero.value(f::g_pszLevelUpRefill, m_oRules.m_bLevelUpRefill);
    const nlohmann::json l_jInt = l_jJ.value(f::g_pszIntGuard, nlohmann::json::object());
    m_oRules.m_iIntFrom = l_jInt.value(f::g_pszFrom, m_oRules.m_iIntFrom);
    m_oRules.m_fIntPer = std::max(0.0f, l_jInt.value(f::g_pszPer, m_oRules.m_fIntPer));
    m_oRules.m_fIntLowPer = std::max(0.0f, l_jInt.value(f::g_pszLowPer, m_oRules.m_fIntLowPer));
    m_oRules.m_fIntMax = std::clamp(l_jInt.value(f::g_pszMax, m_oRules.m_fIntMax), 0.0f, 1.0f);
    const nlohmann::json l_jPoison = l_jJ.value(f::g_pszPoison, nlohmann::json::object());
    m_oRules.m_iPoisonTickMs = std::max(100, l_jPoison.value(f::g_pszTickMs, m_oRules.m_iPoisonTickMs));
    m_oRules.m_fBossPoisonMul = std::max(0.0f, l_jPoison.value(f::g_pszBossMul, m_oRules.m_fBossPoisonMul));
    m_oRules.m_fHeroPoisonMul = std::max(0.0f, l_jPoison.value(f::g_pszHeroMul, m_oRules.m_fHeroPoisonMul));
    m_oRules.m_fWeakAt = l_jJ.value(f::g_pszWeakAt, m_oRules.m_fWeakAt);
    m_oRules.m_fResistAt = l_jJ.value(f::g_pszResistAt, m_oRules.m_fResistAt);

    for (const nlohmann::json& l_jE : l_jJ.value(f::g_pszElements, nlohmann::json::array())) {
        if (!l_jE.is_object() || l_jE.value(f::g_pszId, std::string()).empty()) continue;
        sElementDef l_oE;
        l_oE.m_strId = l_jE.value(f::g_pszId, std::string());
        l_oE.m_strNameKey = l_jE.value(f::g_pszName, std::string());
        l_oE.m_strSign = l_jE.value(f::g_pszSign, std::string());
        l_oE.m_strPromptKey = l_jE.value(f::g_pszPrompt, std::string());
        m_vElements.push_back(l_oE);
    }
    const nlohmann::json l_jSpells = l_jJ.value(f::g_pszSpells, nlohmann::json::object());
    for (auto l_oIt = l_jSpells.begin(); l_oIt != l_jSpells.end(); ++l_oIt) {
        if (l_oIt.key().empty() || l_oIt.key()[0] == '_' || !l_oIt.value().is_object()) continue;
        const nlohmann::json& l_jS = l_oIt.value();
        sSpellDef l_oS;
        l_oS.m_strId = l_oIt.key();
        l_oS.m_strElement = l_jS.value(f::g_pszElement, std::string());
        l_oS.m_iLevel = std::clamp(l_jS.value(f::g_pszLevel, 1), 1, 9);
        l_oS.m_strNameKey = l_jS.value(f::g_pszName, std::string());
        l_oS.m_iLearnLv = std::max(1, l_jS.value(f::g_pszLearnLv, 1));
        l_oS.m_iMp = std::max(0, l_jS.value(f::g_pszMp, 0));
        f_Range(l_jS.value(f::g_pszPower, nlohmann::json()), l_oS.m_iPowerMin, l_oS.m_iPowerMax);
        f_Range(l_jS.value(f::g_pszFoePower, nlohmann::json()), l_oS.m_iFoePowerMin, l_oS.m_iFoePowerMax);
        l_oS.m_bAll = l_jS.value(f::g_pszAll, false);
        const nlohmann::json l_jP = l_jS.value(f::g_pszPoison, nlohmann::json::object());
        l_oS.m_fPoisonPct = std::max(0.0f, l_jP.value(f::g_pszPct, 0.0f)) / 100.0f;   // "pct": percent of the top HP
        l_oS.m_iPoisonTicks = std::max(0, l_jP.value(f::g_pszTicks, 0));
        l_oS.m_strShow = l_jS.value(f::g_pszShow, std::string());
        l_oS.m_strFoeMove = l_jS.value(f::g_pszFoeMove, std::string());
        const nlohmann::json l_jFx = l_jS.value(f::g_pszFx, nlohmann::json::object());
        l_oS.m_oFx.m_strCast = l_jFx.value(f::g_pszCast, std::string());
        l_oS.m_oFx.m_strProjectile = l_jFx.value(f::g_pszProjectile, std::string());
        l_oS.m_oFx.m_strImpact = l_jFx.value(f::g_pszImpact, std::string());
        l_oS.m_oFx.m_strCastSound = l_jFx.value(f::g_pszCastSound, std::string());
        l_oS.m_oFx.m_strHitSound = l_jFx.value(f::g_pszHitSound, std::string());
        l_oS.m_oFx.m_bSky = l_jFx.value(f::g_pszSky, false);
        if (!l_oS.m_strFoeMove.empty()) m_mapFoeMoveSpell[l_oS.m_strFoeMove] = l_oS.m_strId;
        m_mapSpells[l_oS.m_strId] = l_oS;
    }
    m_jShows = l_jJ.value(f::g_pszShows, nlohmann::json::object());
    m_jFoeMoves = l_jJ.value(f::g_pszFoeMoves, nlohmann::json::object());
}

const sElementDef* cMagicBook::f_Element(const std::string& l_strId) const {
    for (const sElementDef& l_oE : m_vElements) if (l_oE.m_strId == l_strId) return &l_oE;
    return nullptr;
}

const sSpellDef* cMagicBook::f_Find(const std::string& l_strId) const {
    const auto l_itS = m_mapSpells.find(l_strId);
    return l_itS == m_mapSpells.end() ? nullptr : &l_itS->second;
}

const sSpellDef* cMagicBook::f_ForFoeMove(const std::string& l_strMoveId) const {
    const auto l_itM = m_mapFoeMoveSpell.find(l_strMoveId);
    return l_itM == m_mapFoeMoveSpell.end() ? nullptr : f_Find(l_itM->second);
}

std::vector<const sSpellDef*> cMagicBook::f_SpellsOf(const std::string& l_strElement) const {
    std::vector<const sSpellDef*> l_vOut;
    for (const auto& [l_strId, l_oS] : m_mapSpells) if (l_oS.m_strElement == l_strElement) l_vOut.push_back(&l_oS);
    std::sort(l_vOut.begin(), l_vOut.end(), [](const sSpellDef* l_pA, const sSpellDef* l_pB) { return l_pA->m_iLevel < l_pB->m_iLevel; });
    return l_vOut;
}

bool cMagicBook::f_AnyLearned(int l_iHeroLv) const {
    for (const auto& [l_strId, l_oS] : m_mapSpells) if (f_Learned(l_oS, l_iHeroLv)) return true;
    return false;
}

std::vector<const sSpellDef*> cMagicBook::f_NewAt(int l_iHeroLv) const {
    std::vector<const sSpellDef*> l_vOut;
    for (const sElementDef& l_oE : m_vElements)
        for (const sSpellDef* l_pS : f_SpellsOf(l_oE.m_strId)) if (l_pS->m_iLearnLv == l_iHeroLv) l_vOut.push_back(l_pS);
    return l_vOut;
}

int cMagicBook::f_MaxMp(int l_iHeroLv, float l_fBonus) const {
    return std::max(0, m_oRules.m_iStartMaxMp + m_oRules.m_iMpPerLevel * std::max(0, l_iHeroLv - 1) + (int)std::floor(l_fBonus));
}

int cMagicBook::f_HeroRaw(const sSpellDef& l_oS, float l_fRoll, float l_fPowerPct) const {
    const int l_iBase = f_Lerp(l_oS.m_iPowerMin, l_oS.m_iPowerMax, l_fRoll);
    return std::max(0, (int)std::lround((float)l_iBase * (1.0f + std::max(-0.9f, l_fPowerPct / 100.0f))));
}

float cMagicBook::f_ResistMul(const sMagicResist& l_oR, const std::string& l_strElement) const {
    const auto l_itM = l_oR.m_mapMul.find(l_strElement);
    const float l_fElement = l_itM == l_oR.m_mapMul.end() ? 1.0f : std::max(0.0f, l_itM->second);
    return l_fElement * f_IntMul(l_oR.m_iInt);
}

float cMagicBook::f_IntMul(int l_iInt) const {
    const int l_iOver = l_iInt - m_oRules.m_iIntFrom;
    if (l_iOver < 0) return 1.0f + (float)-l_iOver * m_oRules.m_fIntLowPer;
    return 1.0f - std::min((float)l_iOver * m_oRules.m_fIntPer, m_oRules.m_fIntMax);
}

int cMagicBook::f_VsTarget(int l_iRaw, const sMagicResist& l_oR, const std::string& l_strElement) const {
    const float l_fMul = f_ResistMul(l_oR, l_strElement);
    if (l_fMul <= 0.0f || l_iRaw <= 0) return 0;
    return std::max(1, (int)std::lround((float)l_iRaw * l_fMul));
}

int cMagicBook::f_FoeRaw(const sSpellDef& l_oS, float l_fRoll) const {
    return f_Lerp(l_oS.m_iFoePowerMin, l_oS.m_iFoePowerMax, l_fRoll);
}

int cMagicBook::f_PoisonTick(const sSpellDef& l_oS, int l_iMaxHp, float l_fMul) const {
    return std::max(1, (int)std::lround((float)std::max(1, l_iMaxHp) * l_oS.m_fPoisonPct * std::max(0.0f, l_fMul)));
}

sMagicResist f_MagicResistFromJson(const nlohmann::json& l_jMagic) {
    sMagicResist l_oR;
    if (!l_jMagic.is_object()) return l_oR;
    const nlohmann::json l_jRes = l_jMagic.value(toms::field::g_pszResist, nlohmann::json::object());
    for (auto l_oIt = l_jRes.begin(); l_oIt != l_jRes.end(); ++l_oIt)
        if (l_oIt.value().is_number()) l_oR.m_mapMul[l_oIt.key()] = std::max(0.0f, l_oIt.value().get<float>());
    l_oR.m_iInt = std::max(0, l_jMagic.value(toms::field::g_pszInt, g_iPlainInt));
    return l_oR;
}

void f_AddSpellChoices(std::vector<sMoveChoice>& l_vMoves, const nlohmann::json& l_jMagic) {
    if (!l_jMagic.is_object()) return;
    const std::vector<sMoveChoice> l_vSpells = f_MoveChoicesFromJson(l_jMagic.value(toms::field::g_pszSpells, nlohmann::json::array()));
    if (l_vSpells.empty()) return;
    int l_iSpellPct = 0;
    for (const sMoveChoice& l_oC : l_vSpells) l_iSpellPct += l_oC.m_iWeight;
    l_iSpellPct = std::clamp(l_iSpellPct, 1, 95);   // its own moves keep at least 5 %
    if (l_vMoves.empty()) l_vMoves.push_back(sMoveChoice{toms::move_kind::g_pszStrike, 1});
    int l_iOwn = 0;
    for (const sMoveChoice& l_oC : l_vMoves) l_iOwn += l_oC.m_iWeight;
    // its own moves share (100 - spells) %, each as its weight's part of them; a spell its chance % of the whole
    for (sMoveChoice& l_oC : l_vMoves) l_oC.m_iWeight *= (100 - l_iSpellPct);
    for (sMoveChoice l_oC : l_vSpells) { l_oC.m_iWeight *= std::max(1, l_iOwn); l_vMoves.push_back(l_oC); }
}

}  // namespace toms
