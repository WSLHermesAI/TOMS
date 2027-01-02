// battle_system_commands.cpp -- the command menu in the fight (docs/gameplay/41; battle_commands.h), part of cBattleSystem:
// when the hero may choose, what each page lists and why a row is gray, and what a chosen command does. Time goes on while
// he chooses (the monsters' bars fill), but no monster attacks before his command is finished (the owner, 2026-12-24,
// Q259), and then each attacks once at most before he chooses again.
#include "arena_state.h"
#include "battle_system.h"

#include "dodge_game.h"
#include "Audio.h"
#include "attack_moment.h"
#include "battle_rules.h"
#include "battle_state.h"
#include "battle_tuning.h"
#include "battle_view_state.h"
#include "equipment_actives.h"
#include "equipment_system.h"
#include "event_bus.h"
#include "field_keys.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"
#include "hero_progress.h"
#include "item_book.h"
#include "item_said.h"
#include "localization.h"
#include "magic_book.h"
#include "owned_gear.h"
#include "play_type.h"
#include "player.h"
#include "res_keys.h"
#include "run_state.h"
#include "scenario_state.h"
#include "skill_picker.h"
#include "special_moves.h"
#include "trait_names.h"
#include "text_keys.h"
#include "tower_names.h"
#include "ui_names.h"
#include "weapon_levels.h"
#include "weapon_play.h"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

// Once, with the battle's rules (f_SetUpAttackMoment): where the menu's rows come from, and who answers it
void toms::cBattleSystem::f_SetUpCommands() {
    m_oCommands.f_SetSource([this](toms::eCommandPage l_eP, const std::string& l_strElement) { return f_CommandRows(l_eP, l_strElement); },
                            [this] {
                                std::vector<int> l_vStanding;
                                for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) if (!m_oCs.m_vFoes[l_nI].f_Down()) l_vStanding.push_back((int)l_nI);
                                return l_vStanding;
                            });
    const nlohmann::json l_jC = m_oTuning.m_jBattleJson.value(toms::field::g_pszCommands, nlohmann::json::object());
    m_oDefend.f_SetRules(toms::f_DefendRulesFromJson(l_jC.value(toms::field::g_pszDefend, nlohmann::json::object())));
    m_oTraits.f_SetRules(toms::f_TraitRulesFromJson(m_oTuning.m_jBattleJson.value(toms::field::g_pszTraits, nlohmann::json::object())));
    m_oShots.f_SetRules(toms::f_ShotRulesFromJson(l_jC.value(toms::field::g_pszShoot, nlohmann::json::object())),
                        toms::f_ShotRulesFromJson(l_jC.value(toms::field::g_pszJump, nlohmann::json::object()).value(toms::field::g_pszCamera, nlohmann::json::object())));
    m_oCloseup.f_SetRules(toms::f_CloseupRulesFromJson(l_jC.value(toms::field::g_pszCloseup, nlohmann::json::object())));
    f_SetUpApproach();
    m_oCommands.f_SetOnEvent([this](const toms::sCommandEvent& l_oE) { f_OnCommandEvent(l_oE); });
}

// ---------- whose turn it is ----------

// The hero may choose: recovered, nothing playing, and no monster about to strike (one whose time is up strikes first)
bool toms::cBattleSystem::f_HeroReady() const {
    if (!m_oCs.m_bActive || m_oCs.m_bWinPending || m_oCs.m_oSkill.m_bOn || m_oCs.m_oAtkBar.m_bCooling || m_oApproach.f_On() || !m_oBView.m_bBattleBoxesKnown) return false;
    if (m_oBView.m_bBattle3DComing && !m_oBView.m_bBattle3DOn) return false;   // the 3D stage still loading: nothing to see yet, no camera to move
    if (f_DodgeOn() || m_upDodge->f_Away()) return false;   // (or he is still running back)
    if (f_CellIntroOn() || f_HeroDown() || f_MomentOn() || f_AttackRunning() || m_oCs.m_iIntroFoeFire >= 0 || m_oCs.m_iAttackPauseMs > 0 || f_FoeReadyToFire()) return false;
    if (const toms::sTutorialStep* l_pStep = f_TutorialStepNow(); l_pStep && l_pStep->m_bHold) return true;
    for (size_t l_nI = 0; l_nI < m_oCs.m_vFoes.size(); l_nI++) {
        const sCombatState::sFoe& l_oF = m_oCs.m_vFoes[l_nI];
        if (l_oF.f_Down() || l_oF.m_iStaggerMs > 0) continue;
        if (l_oF.m_bOpener || l_oF.m_uDanger != 0u || l_oF.m_bPowered) return false;   // a boss's opening special, a special on its way
        if (!l_oF.m_bStruck && f_FoeWarning((int)l_nI)) return false;                  // its "!" shows
    }
    return true;
}

// ---- remembered monsters (docs/gameplay/49 §6.4; memory_echo.h) ----

void toms::cBattleSystem::f_NoteCommand(const toms::sCommandChoice& l_oC) {
    if (l_oC.m_eDo == toms::eHeroCommand::Ability) return;   // no turn of its own
    const bool l_bBreaks = l_oC.m_eDo == toms::eHeroCommand::Item || l_oC.m_eDo == toms::eHeroCommand::Defend;
    m_oMemory.f_Command(l_bBreaks ? std::string() : std::to_string((int)l_oC.m_eDo) + ":" + l_oC.m_strId);
    if (m_oMemory.f_SeenThrough() && m_oCs.m_iTarget < (int)m_oCs.m_vFoes.size() && m_oCs.m_vFoes[(size_t)m_oCs.m_iTarget].m_oEnemy.m_bEcho) {
        f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordSeen), m_oCs.m_iTarget, toms::pop_style::g_pszResist);
        f_BattleEvent(toms::battle_event::g_pszSeen, m_oCs.m_iTarget, -1);
    }
}

int toms::cBattleSystem::f_MemoryHit(int l_iFoe, int l_iDmg) {
    l_iDmg = f_ShellHit(l_iFoe, l_iDmg);
    return l_iFoe >= 0 && l_iFoe < (int)m_oCs.m_vFoes.size() && m_oCs.m_vFoes[(size_t)l_iFoe].m_oEnemy.m_bEcho ? m_oMemory.f_Damage(l_iDmg) : l_iDmg;
}

// The starlight in their cracks, theirs until they fall (once, when the first command can be given: they stand in their places)
void toms::cBattleSystem::f_StepEchoes() {
    if (m_bEchoLit || !m_oMemory.f_On()) return;
    m_bEchoLit = true;
    for (int l_iI = 0; l_iI < (int)m_oCs.m_vFoes.size(); l_iI++)
        if (m_oCs.m_vFoes[(size_t)l_iI].m_oEnemy.m_bEcho && !m_oCs.m_vFoes[(size_t)l_iI].f_Down() && f_ActorOf(l_iI)) f_StartGroundFx(toms::battle_fx::g_pszEchoStars, l_iI);
}

// Each frame of the fight's own time: the menu opens when the hero is ready; a guard runs out
void toms::cBattleSystem::f_StepCommands(int l_iDtMs) {
    if (!m_oCommands.f_Choosing()) m_oDefend.f_Update(l_iDtMs);   // (not while he chooses: no monster attacks then)
    if (m_bWaiting) {   // chosen: it starts when he is there and the camera is still, so nothing moves under the finger
        if ((m_oApproach.f_On() && !m_oApproach.f_There()) || (m_oShots.f_On() && !m_oShots.f_Still())) return;
        m_bWaiting = false;
        f_RunCommand(m_oWaiting);
    }
    if (m_oCommands.f_Turn() == toms::eHeroTurn::Act && !f_ActionOn()) f_EndTurn();   // (its action was cut off)
    if (m_oCommands.f_Turn() != toms::eHeroTurn::Wait || !f_HeroReady()) return;
    f_StepEchoes();
    m_oCommands.f_Open(m_oCs.m_iTarget);
    m_oArena.m_iTutorialPopMs = 0;   // the lesson's words for the menu pop in
    if (m_oMemory.f_Warn()) f_ShowBanner(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszEchoWarn), toms::banner::g_pszLine, 2400);
    f_BattleEvent(toms::battle_event::g_pszChoose, -1, -1);
    // a test's command each turn (a scenario's battle "command"): attack, or wait (the turn is given up)
    if (m_oScenario.m_strCommand == toms::battle_command::g_pszAttack) m_oCommands.f_PickFoe(m_oCs.m_iTarget);
    else if (m_oScenario.m_strCommand == toms::battle_command::g_pszWait) f_EndTurn();
}

// The chosen action still runs: a play (the bow's waits for its pull), a move or a spell
bool toms::cBattleSystem::f_ActionOn() const { return m_oCs.m_oTouch.f_Running() || m_oCs.m_oCombo.f_Running() || m_oCs.m_oSkill.m_bOn; }

// The hero's action is over: he recovers, and the monsters may attack, each once
void toms::cBattleSystem::f_EndTurn() {
    m_oCommands.f_EndTurn();
    for (sCombatState::sFoe& l_oF : m_oCs.m_vFoes) l_oF.m_bStruck = false;
    if (m_oCs.m_bActive && m_oCs.m_ePace == toms::ePace::Cooldown && !m_oCs.m_oAtkBar.m_bCooling) {
        m_oCs.m_oAtkBar.m_bCooling = true;
        m_oCs.m_oAtkBar.m_iCooldownMs = m_oProgress.f_BarCooldownMs();
    }
}

// ---------- what the menu lists ----------

std::string toms::cBattleSystem::f_GaugeWhy() const {
    if (m_oCs.m_iSuperCharge >= m_oRun.f_SuperMax()) return std::string();
    return f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdWhyGauge), toms::field::g_pszN, std::to_string(m_oCs.m_iSuperCharge)), toms::field::g_pszM,
                     std::to_string(m_oRun.f_SuperMax()));
}

// The bag's potions that work in a fight (only HP or MP), each once, in the bag's order
std::vector<std::string> toms::cBattleSystem::f_BattleItems() const {
    std::vector<std::string> l_vOut;
    for (const std::string& l_strId : m_oPl.m_vInv) {
        if (m_oItems.f_Type(l_strId) != toms::item_type::g_pszConsumable || std::find(l_vOut.begin(), l_vOut.end(), l_strId) != l_vOut.end()) continue;
        const nlohmann::json l_jS = m_oItems.f_Stats(l_strId);
        bool l_bPotion = l_jS.is_object() && !l_jS.empty();
        for (const auto& [l_strStat, l_jV] : l_jS.items()) l_bPotion = l_bPotion && (l_strStat == toms::field::g_pszHp || l_strStat == toms::field::g_pszMp) && l_jV.is_number() && l_jV.get<int>() > 0;
        if (l_bPotion) l_vOut.push_back(l_strId);
    }
    return l_vOut;
}

std::vector<toms::sCommandRow> toms::cBattleSystem::f_CommandRows(toms::eCommandPage l_ePage, const std::string& l_strElement) const {
    switch (l_ePage) {
        case toms::eCommandPage::Main: return f_MainRows();
        case toms::eCommandPage::Attack: return f_AttackRows();
        case toms::eCommandPage::Elements: return f_ElementRows();
        case toms::eCommandPage::Spells: return f_SpellRows(l_strElement);
        case toms::eCommandPage::Items: return f_ItemRows();
        case toms::eCommandPage::Target: break;
    }
    return {};
}

std::vector<toms::sCommandRow> toms::cBattleSystem::f_MainRows() const {
    std::vector<toms::sCommandRow> l_vR(4);
    l_vR[0].m_strLabel = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdAttack);
    l_vR[0].m_bOpens = true;
    l_vR[0].m_eOpens = toms::eCommandPage::Attack;
    l_vR[1].m_strLabel = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdDefend);
    l_vR[1].m_eDo = toms::eHeroCommand::Defend;
    if (m_oDefend.f_On()) l_vR[1].m_strWhy = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdWhyDefend), toms::field::g_pszN, std::to_string(m_oDefend.f_SecondsLeft()));
    l_vR[2].m_strLabel = m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszButton);
    l_vR[2].m_bOpens = true;
    l_vR[2].m_eOpens = toms::eCommandPage::Elements;
    if (!f_MagicShown()) l_vR[2].m_strWhy = m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszNone);
    l_vR[3].m_strLabel = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdItem);
    l_vR[3].m_bOpens = true;
    l_vR[3].m_eOpens = toms::eCommandPage::Items;
    if (f_BattleItems().empty()) l_vR[3].m_strWhy = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdWhyItem);
    return l_vR;
}

std::vector<const toms::sSpecialMove*> toms::cBattleSystem::f_WeaponMoves(const std::string& l_strWeapon) const {
    return toms::f_SkillPickMoves(m_oSpecialMoves, l_strWeapon, m_oTuning.m_oWeaponPlay.f_Get(l_strWeapon).m_strUltimate);
}

// The plain attack, the weapon's moves (or its harder play) for a full gauge, the worn gear's ability
std::vector<toms::sCommandRow> toms::cBattleSystem::f_AttackRows() const {
    std::vector<toms::sCommandRow> l_vR;
    toms::sCommandRow l_oN;
    l_oN.m_strLabel = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdNormal);
    l_oN.m_eDo = toms::eHeroCommand::Attack;
    l_oN.m_bAsksFoe = true;
    if (m_oCs.m_ePace == toms::ePace::Stamina && m_oCs.m_fStamina < (float)m_oTuning.m_oPaceSettings.m_iAttackCost) l_oN.m_strWhy = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszNoStamina);
    l_vR.push_back(l_oN);
    const std::string l_strGauge = f_GaugeWhy();
    const std::vector<const toms::sSpecialMove*> l_vMoves = toms::f_SkillPickMoves(m_oSpecialMoves, m_oGear.f_WeaponKey(), f_BoundUltimate());
    for (const toms::sSpecialMove* l_pM : l_vMoves) {
        toms::sCommandRow l_oR;
        l_oR.m_strId = l_pM->m_strId;
        l_oR.m_strLabel = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdUltimate), toms::field::g_pszName, m_oLocale.f_Tr(l_pM->m_strName));
        const int l_iSteps = toms::f_ChargeSteps(*l_pM, m_oCs.m_iSuperCharge, m_oRun.f_SuperMax(), m_oRun.f_BaseSuperMax()), l_iAll = std::max(1, l_pM->m_oPlay.m_iPoints);
        const float l_fCut = l_pM->m_oPlay.m_vTurnDamage.empty() ? (float)l_iSteps / (float)l_iAll : 1.0f;   // a chain: the steps charged so far
        char l_szN[16];
        std::snprintf(l_szN, sizeof(l_szN), "%.2g", (double)(l_pM->m_fDamage * l_fCut * m_oData.m_oUpgrade.f_UltimateX(m_oWeaponLevels.f_Level(m_oGear.f_WeaponKey()))));
        l_oR.m_strSub = f_TrParam(m_oLocale.f_Tr(toms::SKILLPICK_TEXT::g_pszDamage), toms::field::g_pszN, l_szN);
        if (toms::f_Chained(*l_pM))
            l_oR.m_strSub = f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdSteps), toms::field::g_pszN, std::to_string(l_iSteps)), toms::field::g_pszM, std::to_string(l_iAll))
                            + (l_pM->m_oPlay.m_vTurnDamage.empty() ? "  " + l_oR.m_strSub : std::string());
        l_oR.m_eDo = toms::eHeroCommand::Move;
        l_oR.m_bAsksFoe = true;
        l_oR.m_strWhy = l_strGauge;
        if (m_oWeaponLevels.f_Level(m_oGear.f_WeaponKey()) < l_pM->m_iWeaponLevel)   // it opens later (docs/gameplay/42 §8)
            l_oR.m_strSub = l_oR.m_strWhy = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdWhyWeaponLevel), toms::field::g_pszN, std::to_string(l_pM->m_iWeaponLevel));
        l_vR.push_back(l_oR);
    }
    if (l_vMoves.empty()) {
        toms::sCommandRow l_oR;
        const std::string l_strW = m_oGear.f_WeaponKey();
        l_oR.m_strLabel = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdUltimate), toms::field::g_pszName,
                                    m_oData.m_mapEquipmentDefs.count(l_strW) ? m_oItems.f_Name(l_strW, m_oLocale) : m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszUnarmed));
        l_oR.m_eDo = toms::eHeroCommand::Ultimate;
        l_oR.m_bAsksFoe = true;
        l_oR.m_strWhy = l_strGauge;
        l_vR.push_back(l_oR);
    }
    const std::vector<std::string> l_vAbility = toms::f_EquippedActives(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs);
    if (!l_vAbility.empty()) {
        toms::sCommandRow l_oR;
        l_oR.m_strId = l_vAbility[0];
        std::string l_strGear = l_vAbility[0];   // shown by the piece that gives it (an ability has no name of its own)
        const toms::sEquippedSet& l_oWorn = m_oGear.f_Equipped();
        for (const std::string& l_strPiece : {l_oWorn.m_strWeaponId, l_oWorn.m_strArmorId, l_oWorn.m_strTalentId}) {
            const std::vector<std::string> l_vOf = toms::f_EquippedActives({l_strPiece, {}, {}}, m_oData.m_mapEquipmentDefs);
            if (!l_strPiece.empty() && !l_vOf.empty() && l_vOf[0] == l_vAbility[0]) { l_strGear = m_oItems.f_Name(l_strPiece, m_oLocale); break; }
        }
        l_oR.m_strLabel = f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdAbility), toms::field::g_pszName, l_strGear);
        l_oR.m_eDo = toms::eHeroCommand::Ability;
        if (!toms::f_CanUseActive(l_vAbility[0], m_oData.m_mapActiveDefs, m_oCs.m_mapActiveRuntime, m_oCs.m_oActiveStatus)) l_oR.m_strWhy = m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdWhyUsed);
        l_vR.push_back(l_oR);
    }
    return l_vR;
}

std::vector<toms::sCommandRow> toms::cBattleSystem::f_ElementRows() const {
    std::vector<toms::sCommandRow> l_vR;
    const toms::cMagicBook& l_oBook = m_oTuning.m_oMagic;
    for (const toms::sElementDef& l_oE : l_oBook.f_Elements()) {   // each with how many of its spells are learned
        toms::sCommandRow l_oR;
        l_oR.m_strId = l_oE.m_strId;
        l_oR.m_strLabel = m_oLocale.f_Tr(l_oE.m_strNameKey);
        l_oR.m_bOpens = true;
        l_oR.m_eOpens = toms::eCommandPage::Spells;
        int l_iKnown = 0, l_iFirst = 0;
        const std::vector<const toms::sSpellDef*> l_vS = l_oBook.f_SpellsOf(l_oE.m_strId);
        for (const toms::sSpellDef* l_pS : l_vS) {
            if (l_oBook.f_Learned(*l_pS, m_oPl.m_iLv)) l_iKnown++;
            else if (l_iFirst == 0) l_iFirst = l_pS->m_iLearnLv;
        }
        l_oR.m_strSub = std::to_string(l_iKnown) + "/" + std::to_string((int)l_vS.size());
        if (l_iKnown == 0) l_oR.m_strSub = l_oR.m_strWhy = f_TrParam(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszLearnAt), toms::field::g_pszN, std::to_string(l_iFirst));
        l_vR.push_back(l_oR);
    }
    return l_vR;
}

std::vector<toms::sCommandRow> toms::cBattleSystem::f_SpellRows(const std::string& l_strElement) const {
    std::vector<toms::sCommandRow> l_vR;
    const toms::cMagicBook& l_oBook = m_oTuning.m_oMagic;
    const int l_iMp = m_oProgress.f_Mp();
    for (const toms::sSpellDef* l_pS : l_oBook.f_SpellsOf(l_strElement)) {   // by level
        toms::sCommandRow l_oR;
        l_oR.m_strId = l_pS->m_strId;
        l_oR.m_strLabel = m_oLocale.f_Tr(l_pS->m_strNameKey);
        l_oR.m_eDo = toms::eHeroCommand::Spell;
        l_oR.m_bAsksFoe = !l_pS->m_bAll;
        l_oR.m_strSub = f_TrParam(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszMpCost), toms::field::g_pszN, std::to_string(l_pS->m_iMp));
        if (!l_oBook.f_Learned(*l_pS, m_oPl.m_iLv)) l_oR.m_strSub = l_oR.m_strWhy = f_TrParam(m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszLearnAt), toms::field::g_pszN, std::to_string(l_pS->m_iLearnLv));
        else if (l_iMp < l_pS->m_iMp)
            l_oR.m_strWhy = f_TrParam(f_TrParam(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdWhyMp), toms::field::g_pszN, std::to_string(l_pS->m_iMp)), toms::field::g_pszM, std::to_string(l_iMp));
        l_vR.push_back(l_oR);
    }
    return l_vR;
}

std::vector<toms::sCommandRow> toms::cBattleSystem::f_ItemRows() const {
    std::vector<toms::sCommandRow> l_vR;
    for (const std::string& l_strId : f_BattleItems()) {
        const toms::sStatChange l_oC = toms::cItemBook::f_StatChange(m_oItems.f_Stats(l_strId), {});
        toms::sCommandRow l_oR;
        l_oR.m_strId = l_strId;
        l_oR.m_strLabel = m_oItems.f_Name(l_strId, m_oLocale);
        l_oR.m_strSub = "x" + std::to_string(std::count(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_strId));
        l_oR.m_eDo = toms::eHeroCommand::Item;
        const bool l_bHpFull = !l_oC.m_bHasHp || m_oCs.m_iPlayerHP >= m_oProgress.f_EffectiveMaxHp(), l_bMpFull = !l_oC.m_bHasMp || m_oProgress.f_Mp() >= m_oProgress.f_MaxMp();
        if (l_bHpFull && l_bMpFull) l_oR.m_strWhy = m_oLocale.f_Tr(l_oC.m_bHasHp ? toms::BATTLE_TEXT::g_pszCmdWhyHp : toms::BATTLE_TEXT::g_pszCmdWhyFullMp);
        l_vR.push_back(l_oR);
    }
    return l_vR;
}

// ---------- what a command does ----------

void toms::cBattleSystem::f_OnCommandEvent(const toms::sCommandEvent& l_oE) {
    using eKind = toms::sCommandEvent::eKind;
    if (l_oE.m_eKind == eKind::FoeMarked) f_BattleSetTarget(l_oE.m_iFoe);   // (its own sound)
    else if (l_oE.m_eKind == eKind::Denied) {   // gray: what is missing, a moment on the screen (the owner, 2026-12-24, Q261)
        m_oBus.f_Publish(toms::sToast{l_oE.m_strWhy});
        m_oAudio.f_Play(toms::key::g_pszSfxDeny);
    } else if (l_oE.m_eKind == eKind::Chosen) f_DoCommand(l_oE.m_oChoice);
    else m_oAudio.f_Play(l_oE.m_eKind == eKind::Back ? toms::key::g_pszSfxCloseUi : toms::key::g_pszSfxConfirmClick);
}

void toms::cBattleSystem::f_DoCommand(const toms::sCommandChoice& l_oC) {
    m_oArena.m_iTutorialPopMs = 0;   // the lesson's next words pop in, and their hideMs counts from here
    if (l_oC.m_iFoe >= 0 && l_oC.m_iFoe != m_oCs.m_iTarget) f_BattleSetTarget(l_oC.m_iFoe);
    std::vector<int> l_vTargets;
    const bool l_bJump = f_ApproachFor(l_oC);
    if (!l_bJump && !f_ShotFor(l_oC, l_vTargets)) { f_RunCommand(l_oC); return; }
    m_oWaiting = l_oC;
    m_bWaiting = true;
    m_oCommands.f_Act();
    if (l_bJump) f_StartApproach();   // to the monster
    else m_oShots.f_Start(l_vTargets);
}

void toms::cBattleSystem::f_RunCommand(const toms::sCommandChoice& l_oC) {
    m_bCommandStarts = true;
    f_NoteCommand(l_oC);
    switch (l_oC.m_eDo) {
        case toms::eHeroCommand::Attack:
            m_oCommands.f_Act();
            if (f_BattlePlayType() == toms::ePlayType::eTRACK) f_BattleTapAttack();   // its track starts
            else f_ArmTouchPlay(false, toms::f_ComboSettings(m_oTuning.m_oWeaponPlay.f_Get(m_oGear.f_WeaponKey()), m_oWeaponLevels.f_Level(m_oGear.f_WeaponKey())).m_iPoints);
            break;
        case toms::eHeroCommand::Ultimate: f_BattleTapSuper(); break;
        case toms::eHeroCommand::Move:
            if (const toms::sSpecialMove* l_pM = f_SuperUsable() ? m_oSpecialMoves.f_Find(l_oC.m_strId) : nullptr) f_UseMoveAsUltimate(*l_pM);
            break;
        case toms::eHeroCommand::Ability: f_BattleTapActive(); break;   // it arms the next attack or guard: no turn of its own
        case toms::eHeroCommand::Spell: f_MagicCast(l_oC.m_strId); break;
        case toms::eHeroCommand::Item: f_UseBattleItem(l_oC.m_strId); break;
        case toms::eHeroCommand::Defend: f_StartDefend(); break;
    }
    m_bCommandStarts = false;
}

// One potion, one turn (Q263)
void toms::cBattleSystem::f_UseBattleItem(const std::string& l_strId) {
    const auto l_it = std::find(m_oPl.m_vInv.rbegin(), m_oPl.m_vInv.rend(), l_strId);   // the last copy, as the bag's Use
    if (l_it == m_oPl.m_vInv.rend()) return;
    const toms::sStatChange l_oC = toms::cItemBook::f_StatChange(m_oItems.f_Stats(l_strId), {});
    m_oPl.m_vInv.erase(std::next(l_it).base());
    toms::sHeroNumbers l_oWas = m_oProgress.f_Numbers();
    l_oWas.m_iHp = m_oCs.m_iPlayerHP;   // (the fight's own HP)
    if (l_oC.m_bHasHp) {
        const int l_iWas = m_oCs.m_iPlayerHP;
        m_oCs.m_iPlayerHP = std::max(l_iWas, std::min(m_oProgress.f_EffectiveMaxHp(), l_iWas + l_oC.m_iHp));
        f_PopWord("+" + std::to_string(m_oCs.m_iPlayerHP - l_iWas) + " HP", -1, toms::pop_style::g_pszHeal);
    }
    if (l_oC.m_bHasMp) {
        const int l_iWas = m_oProgress.f_Mp();
        m_oProgress.f_GainMp(l_oC.m_iMp);
        f_PopWord("+" + std::to_string(m_oProgress.f_Mp() - l_iWas) + " MP", -1, toms::pop_style::g_pszHeal);
    }
    toms::sHeroNumbers l_oNow = m_oProgress.f_Numbers();
    l_oNow.m_iHp = m_oCs.m_iPlayerHP;
    m_oBus.f_Publish(toms::sToast{toms::f_ItemSaid(m_oItems.f_Name(l_strId, m_oLocale), l_oC, l_oWas, l_oNow, m_oLocale), 2400, true});
    m_oAudio.f_Play(toms::key::g_pszSfxGetItem);
    f_BattleEvent(toms::battle_event::g_pszItem, -1, -1, l_oC.m_iHp, l_strId);
    m_oBus.f_Publish(toms::sProgressChanged{});
    f_StartAttackPause(true);
    f_EndTurn();
}

// Defend (the owner, 2027-01-01): for some seconds, more with the right equipment, the monsters' hits do less and a perfect
// guard is easier, while he goes on choosing and attacking. No point on the ultimate's gauge. battle.json "commands" "defend"
void toms::cBattleSystem::f_StartDefend() {
    m_oDefend.f_Start(toms::f_EquippedDefendSeconds(m_oGear.f_Equipped(), m_oData.m_mapEquipmentDefs));
    f_PlayerLook(toms::state::g_pszParry);
    f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszCmdDefend), -1, toms::pop_style::g_pszBlock);
    f_BattleEvent(toms::battle_event::g_pszDefend, -1, -1, m_oDefend.f_WholeSeconds());
    f_EndTurn();
}
