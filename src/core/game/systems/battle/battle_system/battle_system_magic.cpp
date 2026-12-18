// battle_system_magic.cpp -- the magic in a battle (docs/gameplay/33_MAGIC.md): the hero's spellbook and his spells' hits,
// the monsters' spells and the poison. The spells' numbers and rules are data/magic.json (cMagicBook, magic_book.h); a
// hero spell is played as a special move (its sign drawn, the introduction, then its bolts: battle_system_skills.cpp).
#include "battle_system.h"

#include "battle_party.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "combat_system.h"
#include "field_keys.h"   // toms::field: every data field by its constant
#include "game_helpers.h"
#include "game_names.h"   // toms::battle_event, toms::pop_style, toms::state
#include "hero_progress.h"
#include "localization.h"
#include "magic_book.h"
#include "player.h"
#include "special_moves.h"
#include "text_keys.h"   // toms::<GROUP>_TEXT: every line of text by its key

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace toms::game_detail;

// ---------- the spellbook ----------

bool toms::cBattleSystem::f_MagicShown() const { return m_oTuning.m_oMagic.f_AnyLearned(m_oPl.m_iLv); }

// As the ultimate's button (f_SuperUsable), without its gauge: not while the hero attacks, is hit or waits.
bool toms::cBattleSystem::f_MagicUsable() const {
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || m_oCs.m_oSkill.m_bOn || m_oCs.m_bSkillPickOpen || !f_MagicShown()) return false;
    if (f_CellIntroOn() || f_HeroDown() || f_MomentOn() || f_AttackRunning()) return false;
    if (m_oCs.m_iAttackPauseMs > 0 && m_oCombat.f_HeroFillsInPause(m_oCs)) return false;
    if (f_FoeReadyToFire()) return false;
    return true;
}

void toms::cBattleSystem::f_MagicOpen() {
    if (!f_MagicUsable()) return;
    m_oCs.m_bMagicOpen = true;
    m_oCs.m_strMagicElement.clear();
}

void toms::cBattleSystem::f_MagicClose() {
    m_oCs.m_bMagicOpen = false;
    m_oCs.m_strMagicElement.clear();
}

void toms::cBattleSystem::f_MagicPickElement(const std::string& l_strElement) {
    if (!m_oCs.m_bMagicOpen) return;
    m_oCs.m_strMagicElement = m_oTuning.m_oMagic.f_Element(l_strElement) ? l_strElement : std::string();
}

bool toms::cBattleSystem::f_MagicCast(const std::string& l_strSpellId) {
    const toms::sSpellDef* l_pS = m_oTuning.m_oMagic.f_Find(l_strSpellId);
    if (!l_pS || !m_oTuning.m_oMagic.f_Learned(*l_pS, m_oPl.m_iLv)) return false;
    const toms::sSpecialMove* l_pShow = m_oSpecialMoves.f_Find(l_pS->m_strShow);
    if (!l_pShow) { std::fprintf(stderr, "[magic] the spell '%s' has no show '%s'\n", l_strSpellId.c_str(), l_pS->m_strShow.c_str()); return false; }
    const bool l_bWasOpen = m_oCs.m_bMagicOpen;
    m_oCs.m_bMagicOpen = false;   // (the check below is the hero's, the book aside)
    if (!f_MagicUsable()) { m_oCs.m_bMagicOpen = l_bWasOpen; return false; }
    if (!m_oProgress.f_SpendMp(l_pS->m_iMp)) {
        m_oCs.m_bMagicOpen = l_bWasOpen;
        f_PopWord(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszNotEnough), -1, toms::pop_style::g_pszMoveMiss);
        return false;
    }
    f_MagicClose();
    f_BattleEvent(toms::battle_event::g_pszMagic, -1, m_oCs.m_iTarget, l_pS->m_iMp, l_pS->m_strId);
    m_oCs.m_iHeroMagic++;
    f_StartSkill(*l_pShow, -1);
    m_oCs.m_oSkill.m_pSpell = l_pS;   // (after the start: it clears the run)
    return true;
}

// ---------- the hero's spell lands ----------

// One hit of the hero's spell: its share of the raw damage on the target, or on every monster standing (an "all" spell),
// each by its resistance and INT; a weakness, a resistance or no effect said over it; poison left on it.
bool toms::cBattleSystem::f_SpellHit(int l_iDmg) {
    const toms::sSpellDef& l_oS = *m_oCs.m_oSkill.m_pSpell;
    const toms::cMagicBook& l_oBook = m_oTuning.m_oMagic;
    const int l_iTarget = m_oCs.m_iTarget;
    std::vector<int> l_vOn;
    for (int l_iI = 0; l_iI < (int)m_oCs.m_vFoes.size(); l_iI++)
        if (!m_oCs.m_vFoes[(size_t)l_iI].f_Down() && (l_oS.m_bAll || l_iI == l_iTarget)) l_vOn.push_back(l_iI);
    std::vector<int> l_vFell;
    for (int l_iT : l_vOn) {
        sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iT];
        const float l_fMul = l_oBook.f_ResistMul(l_oF.m_oEnemy.m_oMagic, l_oS.m_strElement);
        const int l_iHit = l_fMul <= 0.0f ? 0 : f_MetalCap(l_iT, l_oBook.f_VsTarget(l_iDmg, l_oF.m_oEnemy.m_oMagic, l_oS.m_strElement), false);
        if (l_iT != l_iTarget) f_PlayBattleFx(l_oS.m_oFx.m_strImpact, l_iT);   // (the target's impact came with its bolt)
        f_BattleEvent(toms::battle_event::g_pszHit, -1, l_iT, l_iHit, toms::battle_event::g_pszMagic);
        f_PopDamage(l_iHit, l_iT, toms::pop_style::g_pszPerfect);
        if (l_fMul <= 0.0f) f_PopWord(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszImmune), l_iT, toms::pop_style::g_pszResist);
        else if (l_fMul >= l_oBook.f_Rules().m_fWeakAt) f_PopWord(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszWeak), l_iT, toms::pop_style::g_pszWeak);
        else if (l_fMul <= l_oBook.f_Rules().m_fResistAt) f_PopWord(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszResist), l_iT, toms::pop_style::g_pszResist);
        if (l_iHit <= 0) continue;
        f_FeelMoment(toms::moment::g_pszHit);
        if (l_oS.m_iPoisonTicks > 0 && !l_oF.m_pPoison) {   // poisoned (a second dose does not stack: it waits for the first to end)
            l_oF.m_pPoison = &l_oS;
            l_oF.m_iPoisonTicks = l_oS.m_iPoisonTicks;
            l_oF.m_iPoisonMs = l_oBook.f_Rules().m_iPoisonTickMs;
            f_PopWord(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszPoisoned), l_iT, toms::pop_style::g_pszPoison);
        }
        f_DamageFoe(l_iT, l_iHit);
        if (!m_oCs.m_bActive) return true;   // a monster event ended it
        if (m_oCs.m_vFoes[(size_t)l_iT].f_Down()) l_vFell.push_back(l_iT);
    }
    const bool l_bTargetFell = std::find(l_vFell.begin(), l_vFell.end(), l_iTarget) != l_vFell.end();
    if (!l_bTargetFell) {   // others fell to an "all" spell: they go down, the bolts go on at the target
        for (int l_iT : l_vFell) f_SpellFoeFell(l_iT, false);
        return !m_oCs.m_bActive || m_oCs.m_bWinPending;
    }
    for (int l_iT : l_vFell) {   // the target fell too: the others fall with it (the win, or the next target, is its hit's)
        if (l_iT == l_iTarget) continue;
        if (!toms::f_AllDown(m_oCs.f_FoeHp())) { f_FoeDown(l_iT); continue; }
        f_BattleEvent(toms::battle_event::g_pszDown, l_iT, -1, 0, m_oCs.m_vFoes[(size_t)l_iT].m_oEnemy.m_strId);
        f_FoeEffectsOnDeath(l_iT);
        f_FoeLook(l_iT, toms::state::g_pszDie);
    }
    const int l_iDmgShown = l_iDmg;
    f_EndSkill();   // (resets cs.skill)
    f_AfterPlayerHit(std::string(), f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCritWin), toms::field::g_pszDmg, std::to_string(l_iDmgShown)));
    return true;
}

// A monster fell to magic (an "all" spell's bolt, or its poison) that was not what the hero's hit resolves: the last one
// standing wins the battle, another plays its fall and stays down.
void toms::cBattleSystem::f_SpellFoeFell(int l_iFoe, bool l_bWasTarget) {
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending) return;
    if (l_bWasTarget || toms::f_AllDown(m_oCs.f_FoeHp())) {
        m_oCs.m_iTarget = l_iFoe;
        f_AfterPlayerHit(std::string(), m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCritWin));
        return;
    }
    f_FoeDown(l_iFoe);
}

// ---------- the monsters' spells ----------

int toms::cBattleSystem::f_FoeSpellRaw(int l_iFoe, const toms::sSpellDef& l_oS) {
    std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
    const float l_fMul = l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size() ? m_oCs.m_vFoes[(size_t)l_iFoe].m_fAtkMul : 1.0f;
    return std::max(1, (int)std::lround((float)m_oTuning.m_oMagic.f_FoeRaw(l_oS, l_oU(m_oMoveRng)) * l_fMul));
}

// Its spell's looks, bound to it (the 2026-11-13 rule): the cast on it, its sound; the bolt falls from above the hero (thunder,
// light) or flies from it (dark, poison), its impact and hit sound where it lands. The higher spells send more round him.
void toms::cBattleSystem::f_FoeSpellFx(int l_iFoe, const toms::sSpellDef& l_oS, bool l_bReaches) {
    std::uniform_real_distribution<float> l_oU(0.0f, 1.0f);
    if (!l_oS.m_oFx.m_strCast.empty()) f_PlayBattleFx(l_oS.m_oFx.m_strCast, l_iFoe);
    if (!l_oS.m_oFx.m_strCastSound.empty()) f_PlayFoeSound(l_iFoe, l_oS.m_oFx.m_strCastSound, 0.92f + 0.16f * l_oU(m_oShakeRng));
    const glm::vec4 l_v4Hero = f_FighterBox(-1);
    const glm::vec2 l_v2Hero(l_v4Hero.x + l_v4Hero.z * 0.55f, l_v4Hero.y + l_v4Hero.w * 0.3f);
    for (int l_iK = 0; l_iK <= std::max(0, l_oS.m_iLevel - 2); l_iK++) {
        const bool l_bMain = l_iK == 0;
        const glm::vec2 l_v2To = l_bMain ? l_v2Hero : glm::vec2(l_v4Hero.x + l_v4Hero.z * (-0.2f + 1.4f * l_oU(m_oShakeRng)), l_v4Hero.y + l_v4Hero.w * (0.4f + 0.5f * l_oU(m_oShakeRng)));
        const glm::vec2 l_v2From = l_oS.m_oFx.m_bSky ? glm::vec2(l_v2To.x + 120.0f + 140.0f * l_oU(m_oShakeRng), -60.0f - 80.0f * l_oU(m_oShakeRng))
                                                     : f_FighterCentre(l_iFoe);
        const int l_iFlight = (l_oS.m_oFx.m_bSky ? 300 : 380) + (l_bMain ? 0 : (int)(160.0f * l_oU(m_oShakeRng)));
        const std::string l_strSmall = l_bMain ? std::string() : std::string("_small");
        f_LaunchBattleFx(l_oS.m_oFx.m_strProjectile + l_strSmall, l_v2From, l_v2To, l_iFlight,
                         l_bReaches ? l_oS.m_oFx.m_strImpact + l_strSmall : std::string(), l_bReaches && l_bMain ? l_oS.m_oFx.m_strHitSound : std::string());
    }
}

void toms::cBattleSystem::f_PoisonHero(int l_iFoe, const toms::sSpellDef& l_oS) {
    if (l_oS.m_iPoisonTicks <= 0 || m_oCs.m_pHeroPoison) return;
    m_oCs.m_pHeroPoison = &l_oS;
    m_oCs.m_iHeroPoisonTicks = l_oS.m_iPoisonTicks;
    m_oCs.m_iHeroPoisonMs = m_oTuning.m_oMagic.f_Rules().m_iPoisonTickMs;
    m_oCs.m_iHeroPoisonFrom = l_iFoe;
    f_PopWord(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszPoisoned), -1, toms::pop_style::g_pszPoison);
}

// ---------- the poison ----------

// Every poison.tickMs of the fight's own time (it waits with the clocks): a share of the max HP, a boss's less, the hero's
// less again. A monster may fall to it; the hero never does (it leaves him 1 HP).
void toms::cBattleSystem::f_StepPoison(int l_iDtMs) {
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending) return;
    const toms::sMagicRules& l_oR = m_oTuning.m_oMagic.f_Rules();
    for (int l_iI = 0; l_iI < (int)m_oCs.m_vFoes.size() && m_oCs.m_bActive && !m_oCs.m_bWinPending; l_iI++) {
        sCombatState::sFoe& l_oF = m_oCs.m_vFoes[(size_t)l_iI];
        if (!l_oF.m_pPoison || l_oF.f_Down()) continue;
        l_oF.m_iPoisonMs -= l_iDtMs;
        if (l_oF.m_iPoisonMs > 0) continue;
        l_oF.m_iPoisonMs += l_oR.m_iPoisonTickMs;
        const int l_iTick = m_oTuning.m_oMagic.f_PoisonTick(*l_oF.m_pPoison, l_oF.m_oEnemy.m_iHp, l_oF.m_oEnemy.m_bBoss ? l_oR.m_fBossPoisonMul : 1.0f);
        if (--l_oF.m_iPoisonTicks <= 0) l_oF.m_pPoison = nullptr;
        f_BattleEvent(toms::battle_event::g_pszPoison, -1, l_iI, l_iTick);
        f_PopDamage(l_iTick, l_iI, toms::pop_style::g_pszPoison);
        f_DamageFoe(l_iI, l_iTick);
        if (m_oCs.m_bActive && m_oCs.m_vFoes[(size_t)l_iI].f_Down()) f_SpellFoeFell(l_iI, l_iI == m_oCs.m_iTarget);
    }
    if (!m_oCs.m_pHeroPoison || !m_oCs.m_bActive || m_oCs.m_bWinPending || m_oCs.m_bLosePending) return;
    m_oCs.m_iHeroPoisonMs -= l_iDtMs;
    if (m_oCs.m_iHeroPoisonMs > 0) return;
    m_oCs.m_iHeroPoisonMs += l_oR.m_iPoisonTickMs;
    const int l_iTick = m_oTuning.m_oMagic.f_PoisonTick(*m_oCs.m_pHeroPoison, m_oProgress.f_EffectiveMaxHp(), l_oR.m_fHeroPoisonMul);
    if (--m_oCs.m_iHeroPoisonTicks <= 0) { m_oCs.m_pHeroPoison = nullptr; m_oCs.m_iHeroPoisonFrom = -1; }
    const int l_iDmg = std::min(l_iTick, std::max(0, m_oCs.m_iPlayerHP));
    if (l_iDmg <= 0) return;
    m_oCs.m_iPlayerHP -= l_iDmg;
    m_oCs.m_iDamageTaken += l_iDmg;
    f_BattleEvent(toms::battle_event::g_pszPoison, -1, -1, l_iDmg);
    f_PopDamage(l_iDmg, -1, toms::pop_style::g_pszPoison);
    // Q180 (docs/gameplay/33 §6): a tick bigger than the HP left knocks the hero out, like a hit does.
    if (m_oCs.m_iPlayerHP > 0) return;
    if (m_oCs.m_bSurvivalArmed) {   // a_sanctuary_echo: once per battle, 1 HP is left instead
        m_oCs.m_bSurvivalArmed = false;
        m_oCs.m_iPlayerHP = 1;
        m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszSanctuarySurvive);
        return;
    }
    m_oCs.m_pHeroPoison = nullptr;
    m_oCs.m_iHeroPoisonFrom = -1;
    m_oCs.m_strLog = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszPlayerDown);
    f_BattleEvent(toms::battle_event::g_pszDown, -1, -1);
    f_StartLoseMoment();
}
