// story_system.cpp -- see story_system.h: the story's events, their actions and what a chapter grants. Its other parts:
// story_system/.
#include "story_system.h"

#include "Audio.h"
#include "battle_state.h"
#include "battle_system.h"
#include "dialogue_state.h"
#include "ending_system.h"
#include "event_bus.h"
#include "field_keys.h"
#include "floor_rules.h"
#include "game_art.h"
#include "game_condition.h"
#include "game_content.h"
#include "game_events.h"
#include "game_helpers.h"
#include "game_names.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "main_screen_node.h"
#include "mission_system.h"
#include "overlays.h"
#include "owned_gear.h"
#include "player.h"
#include "player_stats.h"
#include "res_keys.h"
#include "run_state.h"
#include "save_system.h"
#include "stage.h"
#include "stair_links.h"
#include "story_actions.h"
#include "story_controller.h"
#include "story_signals.h"
#include "text_keys.h"

#include <json.hpp>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

using namespace toms::game_detail;

void toms::cStorySystem::f_FinishTalkEvent(const std::string& l_strEventId) {
    if (!l_strEventId.empty()) f_CompleteEvent(l_strEventId);
}

bool toms::cStorySystem::f_CanRepeat(const std::string& l_strEventId) const {
    auto l_itDef = m_oData.m_mapEventDefs.find(l_strEventId);
    if (l_itDef == m_oData.m_mapEventDefs.end() || l_itDef->second.m_bOnce) return false;
    return l_itDef->second.m_iMaxTimes <= 0 || m_oRun.f_EventCount(l_strEventId) < l_itDef->second.m_iMaxTimes;
}

bool toms::cStorySystem::f_CompleteEvent(const std::string& l_strEventId, int l_iDepth) {
    if (l_strEventId.empty()) return false;
    const bool l_bAgain = m_oRun.f_EventFinished(l_strEventId);
    if (l_bAgain && !f_CanRepeat(l_strEventId)) return false;
    if (auto l_itDef = m_oData.m_mapEventDefs.find(l_strEventId); l_itDef != m_oData.m_mapEventDefs.end()) f_RunStoryActions(l_itDef->second.m_jActions);
    m_oRun.f_CountEvent(l_strEventId);
    if (!l_bAgain) m_oFloorRules.f_FinishEvent(l_strEventId, l_iDepth);   // the first run: flag, log, `next`, stairs
    else m_oBus.f_Publish(toms::sProgressChanged{});                  // a repeat: its actions only
    return true;
}

void toms::cStorySystem::f_NoticeEventTitle(const std::string& l_strEventId) {
    auto l_itDef = m_oData.m_mapEventDefs.find(l_strEventId);
    std::string l_strTitle = l_itDef == m_oData.m_mapEventDefs.end() ? l_strEventId : m_oLocale.f_Tr(l_itDef->second.m_strTitleKey);
    if (l_itDef != m_oData.m_mapEventDefs.end() && l_strTitle == l_itDef->second.m_strTitleKey) l_strTitle = l_strEventId;
    m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszProgressTitle), l_strTitle});   // (a dialog: announce.h)
}

void toms::cStorySystem::f_WakeEvent(const std::string& l_strEventId, int l_iDepth) {
    if (l_strEventId.empty() || (m_oRun.f_EventFinished(l_strEventId) && !f_CanRepeat(l_strEventId))) return;
    m_oRun.f_MarkEventStarted(l_strEventId);
    auto l_itDef = m_oData.m_mapEventDefs.find(l_strEventId);
    if (l_itDef == m_oData.m_mapEventDefs.end() || l_itDef->second.m_strTrigger != toms::event_trigger::g_pszChain || l_iDepth > 32) return;   // 32: a loop in the data
    if (!f_Holds(l_itDef->second.m_jRequires)) return;
    f_NoticeEventTitle(l_strEventId);   // no tile, no NPC: the player sees its title (decision, 2026-10-16)
    f_CompleteEvent(l_strEventId, l_iDepth + 1);
}

void toms::cStorySystem::f_FireLinkedEvents(const sEntity& l_oE) {
    for (const std::string& l_strId : l_oE.m_vLinks) {
        auto l_itDef = m_oData.m_mapEventDefs.find(l_strId);
        if (m_oRun.f_EventFinished(l_strId) && !f_CanRepeat(l_strId)) continue;
        if (l_itDef != m_oData.m_mapEventDefs.end() && l_itDef->second.m_strTrigger == toms::event_trigger::g_pszTalk) { m_oRun.f_MarkEventStarted(l_strId); continue; }   // a topic
        if (l_itDef != m_oData.m_mapEventDefs.end() && l_itDef->second.m_strTrigger == toms::event_trigger::g_pszMonsterDied) {   // after the battle (f_FireMonsterDied)
            if (std::find(m_vMonsterDied.begin(), m_vMonsterDied.end(), l_strId) == m_vMonsterDied.end()) m_vMonsterDied.push_back(l_strId);
            continue;
        }
        if (l_itDef != m_oData.m_mapEventDefs.end() && !f_Holds(l_itDef->second.m_jRequires)) { m_oRun.f_MarkEventStarted(l_strId); continue; }
        f_NoticeEventTitle(l_strId);
        f_CompleteEvent(l_strId);
    }
    if (!l_oE.m_vLinks.empty()) m_oBus.f_Publish(toms::sProgressChanged{});
}

void toms::cStorySystem::f_VarChanged(const std::string& l_strVar) {
    if (l_strVar.empty() || m_oDlg.m_iVarChangeDepth >= 16) return;   // 16: events that keep changing each other's variables
    ++m_oDlg.m_iVarChangeDepth;
    std::vector<std::string> l_vFire;
    for (const auto& [l_strId, l_oD] : m_oData.m_mapEventDefs)
        if (l_oD.m_strTrigger == toms::event_trigger::g_pszVarChanged && l_oD.m_strTriggerVar == l_strVar) l_vFire.push_back(l_strId);
    for (const std::string& l_strId : l_vFire) {
        if (m_oRun.f_EventFinished(l_strId) && !f_CanRepeat(l_strId)) continue;
        if (!f_Holds(m_oData.m_mapEventDefs[l_strId].m_jRequires)) continue;
        f_NoticeEventTitle(l_strId);
        f_CompleteEvent(l_strId);
    }
    --m_oDlg.m_iVarChangeDepth;
}

void toms::cStorySystem::f_FireFloorEntered(const std::string& l_strFloor) {
    std::vector<std::string> l_vFire;
    for (const auto& [l_strId, l_oD] : m_oData.m_mapEventDefs)
        if (l_oD.m_strTrigger == toms::event_trigger::g_pszFloorEntered && l_oD.m_strTriggerFloor == l_strFloor) l_vFire.push_back(l_strId);
    for (const std::string& l_strId : l_vFire)
        if (!m_oRun.f_EventFinished(l_strId) && f_Holds(m_oData.m_mapEventDefs[l_strId].m_jRequires)) f_CompleteEvent(l_strId);
}

void toms::cStorySystem::f_FireMonsterDied() {
    if (m_vMonsterDied.empty() || m_oOverlays.f_ModalActive()) return;
    const std::vector<std::string> l_vFire = std::move(m_vMonsterDied);
    m_vMonsterDied.clear();
    for (const std::string& l_strId : l_vFire) f_CompleteEvent(l_strId);   // no condition: its actions (a chest's sound and dialog)
}

void toms::cStorySystem::f_RunStoryActions(const nlohmann::json& l_jActions) {
    if (l_jActions.is_null()) return;
    // A local class has the member function's access: Game's own state is changed directly.
    struct sEffects : toms::story::cStoryEffects {
        toms::cStorySystem& m_oG;
        explicit sEffects(toms::cStorySystem& l_oGame) : m_oG(l_oGame) {}
        int* f_Stat(const std::string& l_strS) {
            sPlayer& l_oP = m_oG.m_oPl;
            if (l_strS == "hp") return &l_oP.m_iHp;
            if (l_strS == "maxhp") return &l_oP.m_iMaxhp;
            if (l_strS == "atk") return &l_oP.m_iAtk;
            if (l_strS == "def") return &l_oP.m_iDef;
            if (l_strS == "gold") return &l_oP.m_iGold;
            if (l_strS == "lv") return &l_oP.m_iLv;
            for (const sAttrDef& l_oA : m_oG.m_oStats.f_Defs()) if (l_oA.m_strId == l_strS) return &l_oP.m_mapAttrs[l_oA.m_strId];   // str, dex, ... (stats.json)
            return nullptr;
        }
        void f_Note(const std::string& l_strS, int l_iDelta) {
            std::string l_strName = l_strS;
            for (const sAttrDef& l_oA : m_oG.m_oStats.f_Defs()) if (l_oA.m_strId == l_strS && !l_oA.m_strShortName.empty()) l_strName = l_oA.m_strShortName;
            if (l_strName == l_strS) { std::string l_strUp; for (char l_cC : l_strS) l_strUp += (char)std::toupper((unsigned char)l_cC); l_strName = l_strUp; }
            m_oG.m_vNotifications.push_back({l_strName + (l_iDelta >= 0 ? " +" : " ") + std::to_string(l_iDelta), 3200});
        }
        bool f_AddStat(const std::string& l_strS, int l_iDelta) override {
            if (l_strS == "exp") { if (l_iDelta > 0) m_oG.m_oProgress.f_GainExp(l_iDelta); else m_oG.m_oPl.m_iExp = std::max(0, m_oG.m_oPl.m_iExp + l_iDelta); f_Note(l_strS, l_iDelta); return true; }
            int* l_pV = f_Stat(l_strS);
            if (!l_pV) return false;
            *l_pV = std::max(0, *l_pV + l_iDelta);
            if (l_strS == "hp") *l_pV = std::max(1, std::min(*l_pV, m_oG.m_oProgress.f_EffectiveMaxHp()));
            f_Note(l_strS, l_iDelta);
            return true;
        }
        bool f_SetStat(const std::string& l_strS, int l_iValue) override {
            if (l_strS == "exp") { m_oG.m_oPl.m_iExp = std::max(0, l_iValue); return true; }
            int* l_pV = f_Stat(l_strS);
            if (!l_pV) return false;
            *l_pV = std::max(0, l_iValue);
            if (l_strS == "hp") *l_pV = std::max(1, std::min(*l_pV, m_oG.m_oProgress.f_EffectiveMaxHp()));
            return true;
        }
        bool f_Give(const std::string& l_strItem, int l_iCount) override {
            if (l_strItem.empty()) return false;
            for (int l_iI = 0; l_iI < l_iCount; ++l_iI) m_oG.f_ReceiveItem(l_strItem);
            std::string l_strName = m_oG.m_oItems.f_Name(l_strItem, m_oG.m_oLocale);
            if (l_iCount > 1) l_strName += " x" + std::to_string(l_iCount);
            m_oG.m_oBus.f_Publish(toms::sAnnounce{m_oG.m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszItemTitle), toms::f_FillText(m_oG.m_oLocale.f_Tr(toms::EVENT_TEXT::g_pszGotItem), {{toms::field::g_pszItem, l_strName}})});   // (a dialog: announce.h)
            return true;
        }
        bool f_Take(const std::string& l_strItem, int l_iCount) override {
            sPlayer& l_oP = m_oG.m_oPl;
            int* l_pKey = l_strItem == "key_yellow" ? &l_oP.m_iKeyYellow : l_strItem == "key_blue" ? &l_oP.m_iKeyBlue : l_strItem == "key_red" ? &l_oP.m_iKeyRed : nullptr;
            if (l_pKey) { if (*l_pKey < l_iCount) return false; *l_pKey -= l_iCount; return true; }
            if ((int)std::count(l_oP.m_vInv.begin(), l_oP.m_vInv.end(), l_strItem) < l_iCount) return false;
            for (int l_iI = 0; l_iI < l_iCount; ++l_iI) l_oP.m_vInv.erase(std::find(l_oP.m_vInv.begin(), l_oP.m_vInv.end(), l_strItem));
            m_oG.m_vNotifications.push_back({toms::f_FillText(m_oG.m_oLocale.f_Tr(toms::EVENT_TEXT::g_pszGaveItem), {{toms::field::g_pszItem, m_oG.m_oItems.f_Name(l_strItem, m_oG.m_oLocale)}}), 3200});
            return true;
        }
        void f_SetVar(const std::string& l_strV, int l_iValue) override {
            const int l_iBefore = m_oG.m_oRun.f_Var(l_strV);
            m_oG.m_oRun.f_SetVar(l_strV, l_iValue);
            if (m_oG.m_oRun.f_Var(l_strV) != l_iBefore) m_oG.f_VarChanged(l_strV);
        }
        void f_AddVar(const std::string& l_strV, int l_iDelta) override {
            const int l_iBefore = m_oG.m_oRun.f_Var(l_strV);
            m_oG.m_oRun.f_AddVar(l_strV, l_iDelta);
            if (m_oG.m_oRun.f_Var(l_strV) != l_iBefore) m_oG.f_VarChanged(l_strV);
        }
        void f_SetFlag(const std::string& l_strF) override { if (!l_strF.empty()) { m_oG.m_oRun.f_SetFlag(l_strF, true); m_oG.f_MissionProgress(toms::mission::g_pszFlag, l_strF); } }
        void f_SetStoryFlag(const std::string& l_strF) override { if (!l_strF.empty()) { toms::f_SetStoryFlag(m_oG.m_oMeta, l_strF); m_oG.f_MissionProgress(toms::mission::g_pszFlag, l_strF); } }
        void f_AddCounter(const std::string& l_strC, int l_iDelta) override { if (!l_strC.empty() && l_iDelta != 0) m_oG.m_oRun.f_AddCounter(l_strC, l_iDelta); }
        void f_FireEvent(const std::string& l_strId) override { m_oG.f_WakeEvent(l_strId); }
        void f_Message(const std::string& l_strKey) override { m_oG.m_oBus.f_Publish(toms::sAnnounce{m_oG.m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszHintTitle), m_oG.m_oLocale.f_Tr(l_strKey)}); }   // an event's words: a dialog
        bool f_Other(const nlohmann::json& l_jA) override { m_oG.f_RunDialogueAction(l_jA); return true; }
    } l_oFx(*this);
    const toms::story::sRunReport l_oRep = toms::story::f_RunActions(l_jActions, l_oFx);
    for (const std::string& l_strP : l_oRep.m_vProblems) fprintf(stderr, "[story] action failed: %s\n", l_strP.c_str());
    m_oBus.f_Publish(toms::sProgressChanged{});
}

void toms::cStorySystem::f_RunDialogueAction(const nlohmann::json& l_jAction) {
    if (!l_jAction.is_object()) return;
    std::string l_strType = l_jAction.value(toms::field::g_pszType, std::string());
    if (l_strType == "tryWeapon") { f_TryWeapon(l_jAction.value(toms::field::g_pszWeapon, std::string())); return; }   // docs/gameplay/07 phase 3
    if (l_strType == "chooseWeapon") { f_ChooseWeapon(); return; }
    if (l_strType == "miniGame") { f_EndDialogue(); f_OpenMiniGame(l_jAction.value(toms::field::g_pszId, std::string())); return; }   // docs/gameplay/07 phase 6
    // the story revamp's verbs (docs/gameplay/23 §5, §7): a rescue, a scene, the village's services
    if (l_strType == toms::story_action::g_pszRescue) { f_RescueNpc(l_jAction.value(toms::field::g_pszNpc, std::string()), l_jAction.value(toms::field::g_pszText, std::string(toms::VILLAGE_TEXT::g_pszRescued))); return; }
    if (l_strType == toms::story_action::g_pszStartDialogue) {   // a story scene: a floor event (or a talk) opens a dialogue file
        const std::string l_strId = l_jAction.value(toms::field::g_pszDialogue, std::string());
        if (!l_strId.empty() && f_ReadDialogue(l_strId).is_object()) { f_StartDialogue(l_strId); m_oDlg.m_bDlgReplaced = true; }
        return;
    }
    if (l_strType == toms::story_action::g_pszCinematic) {   // a scene (docs/gameplay/48); the game plays it, or the talk where it cannot
        m_oBus.f_Publish(sCinematicAsked{l_jAction.value(toms::field::g_pszScene, std::string()), l_jAction.value(toms::field::g_pszTalk, std::string())});
        return;
    }
    if (l_strType == toms::story_action::g_pszRevealChest) { m_oFloorRules.f_RevealChest(l_jAction.value(toms::field::g_pszChest, std::string())); return; }   // data/chests.json
    if (l_strType == toms::story_action::g_pszUnlockWeapon) { m_oBus.f_Publish(sWeaponBuildAsked{l_jAction.value(toms::field::g_pszWeapon, std::string())}); return; }   // store.json "build"
    if (l_strType == toms::story_action::g_pszOpenStore) { f_EndDialogue(); m_oBus.f_Publish(sStoreAsked{}); return; }   // a villager's shop (Pip's)
    if (l_strType == toms::story_action::g_pszOpenSmith) {   // the blacksmith's upgrades (docs/gameplay/30): the main screen's smith panel
        f_EndDialogue();
        if (m_oOverlays.f_MainOpen() && f_SmithOpen()) { m_oMain.f_ShowPanel(toms::eMainPanel::Smith); m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick); }
        else m_vNotifications.push_back({m_oLocale.f_Tr(f_SmithOpen() ? toms::TOWER_TEXT::g_pszSmithGoMain : toms::TOWER_TEXT::g_pszSmithLocked), 2500});
        return;
    }
    if (l_strType == "ending") {   // the story's end (docs/gameplay/23 §6): "id" one ending, or "among": the first whose conditions hold
        std::vector<std::string> l_vAmong;
        if (l_jAction.contains(toms::field::g_pszAmong) && l_jAction[toms::field::g_pszAmong].is_array())
            for (const auto& l_jId : l_jAction[toms::field::g_pszAmong]) if (l_jId.is_string()) l_vAmong.push_back(l_jId.get<std::string>());
        std::string l_strId = l_jAction.value(toms::field::g_pszId, std::string());
        if (l_strId.empty() && !l_vAmong.empty()) {
            cGameConditionContext l_oCtx(m_oPl, m_oMeta, m_mapMissionTrackers, m_oRun, m_oGear.f_Equipped());
            const toms::sEndingDefinition* l_pE = toms::f_CheckNamedEndings(m_oData.m_oEndingsTable, l_vAmong, l_oCtx);
            if (l_pE) l_strId = l_pE->m_strId;
        }
        if (l_strId.empty()) { std::fprintf(stderr, "[story] ending: no ending matched\n"); return; }
        f_EndDialogue();
        f_TriggerEnding(l_strId);
        return;
    }
    if (l_strType == toms::story_action::g_pszHeal) {   // a villager's healing: full HP for its cost in gold
        const int l_iCost = std::max(0, l_jAction.value(toms::field::g_pszCost, 0));
        if (m_oPl.m_iGold < l_iCost) { m_vNotifications.push_back({m_oLocale.f_Tr(toms::VILLAGE_TEXT::g_pszNoGold), 3200}); return; }
        m_oPl.m_iGold -= l_iCost;
        m_oPl.m_iHp = m_oProgress.f_EffectiveMaxHp();
        m_vNotifications.push_back({m_oLocale.f_Tr(toms::VILLAGE_TEXT::g_pszHealed), 3200});
        m_oBus.f_Publish(toms::sProgressChanged{});
        return;
    }
    if (l_strType == toms::story_action::g_pszRestoreMp) {   // an event's or a villager's MP refill (Q181)
        const int l_iCost = std::max(0, l_jAction.value(toms::field::g_pszCost, 0));
        if (m_oPl.m_iGold < l_iCost) { m_vNotifications.push_back({m_oLocale.f_Tr(toms::VILLAGE_TEXT::g_pszNoGold), 3200}); return; }
        m_oPl.m_iGold -= l_iCost;
        m_oProgress.f_FillMp();
        m_vNotifications.push_back({m_oLocale.f_Tr(toms::MAGIC_TEXT::g_pszMpRestored), 3200});
        m_oBus.f_Publish(toms::sProgressChanged{});
        return;
    }
    if (l_strType == toms::story_action::g_pszGive) {
        std::string l_strItemId = l_jAction.value(toms::field::g_pszItemId, std::string());
        if (!l_strItemId.empty()) f_ReceiveItem(l_strItemId);
    } else if (l_strType == toms::story_action::g_pszSetStoryFlag) {
        std::string l_strFlag = l_jAction.value(toms::field::g_pszFlag, std::string());
        if (!l_strFlag.empty()) { toms::f_SetStoryFlag(m_oMeta, l_strFlag); f_MissionProgress(toms::mission::g_pszFlag, l_strFlag); }
    } else if (l_strType == toms::story_action::g_pszEnterBattle) {
        // Only meaningful after a dialogue_gate encounter (movePlayer) stashed an enemy.
        if (m_bHasPendingEncounter) {
            m_oDlg.m_bInDialogue = false;
            m_bHasPendingEncounter = false;
            m_oBattleSys.f_StartCombat(m_oPendingEncounterEnemy, m_oFloorRules.f_PartyOf(m_oPendingEncounterEnemy));
        }
    } else if (l_strType == toms::story_action::g_pszStartMission) {
        std::string l_strMissionId = l_jAction.value(toms::field::g_pszMissionId, std::string());
        if (!l_strMissionId.empty()) f_StartMission(l_strMissionId);
    } else if (l_strType == toms::story_action::g_pszClaimMission) {
        std::string l_strMissionId = l_jAction.value(toms::field::g_pszMissionId, std::string());
        if (!l_strMissionId.empty()) f_ClaimMission(l_strMissionId);
    } else if (l_strType == toms::story_action::g_pszMakeChoice) {
        // S3: record a main-line decision (docs/story/STORY_DATA_SCHEMA.md section 4.1). Main-line choices
        // are irreversible, so the first answer sticks even if the node is reached again.
        std::string l_strChoiceId = l_jAction.value(toms::field::g_pszChoiceId, std::string());
        std::string l_strOptionId = l_jAction.value(toms::field::g_pszOptionId, std::string());
        if (!l_strChoiceId.empty() && !l_strOptionId.empty()) {
            m_oRun.f_MakeChoice(l_strChoiceId, l_strOptionId, l_jAction.value(toms::field::g_pszReversible, false));
            // The option's effects travel with the action: the chapter file is the authority
            // (section 4.1's option entry) and the dialogue node mirrors it, the same way every other
            // data-driven effect in this project is declared where it is used.
            if (l_jAction.contains(toms::field::g_pszSetFlags) && l_jAction[toms::field::g_pszSetFlags].is_array())
                for (auto& l_jF : l_jAction[toms::field::g_pszSetFlags])
                    if (l_jF.is_string()) m_oRun.f_SetFlag(l_jF.get<std::string>());
            if (l_jAction.contains(toms::field::g_pszCounters) && l_jAction[toms::field::g_pszCounters].is_object())
                for (auto& [l_strName, l_jDelta] : l_jAction[toms::field::g_pszCounters].items())
                    if (l_jDelta.is_number_integer()) m_oRun.f_AddCounter(l_strName, l_jDelta.get<int>());
            // M9: a main-line choice that's also a side story's payoff (e.g. ss_04's return/study
            // split) can bundle the skill grant and the side-story completion right here, reusing
            // the two verbs below instead of inventing a second action per dialogue choice.
            if (l_jAction.contains(toms::field::g_pszGrantSkill) && l_jAction[toms::field::g_pszGrantSkill].is_string())
                f_RunDialogueAction({{toms::field::g_pszType, toms::story_action::g_pszUnlockSkill}, {toms::field::g_pszSkillId, l_jAction[toms::field::g_pszGrantSkill]}});
            if (l_jAction.contains(toms::field::g_pszCompleteSideStory) && l_jAction[toms::field::g_pszCompleteSideStory].is_string())
                f_RunDialogueAction({{toms::field::g_pszType, toms::story_action::g_pszSetSideStoryState},
                                    {toms::field::g_pszSideStoryId, l_jAction[toms::field::g_pszCompleteSideStory]}, {toms::field::g_pszState, toms::mission::g_pszCompleted}});
        }
    } else if (l_strType == toms::story_action::g_pszAddCounter) {
        // S3: the three accumulators (insight / resolve / humanity). Clamped by RunStoryState to the
        // range declared in data/story/counters.json.
        std::string l_strName = l_jAction.value(toms::field::g_pszCounter, std::string());
        int l_iDelta = l_jAction.value(toms::field::g_pszDelta, 0);
        if (!l_strName.empty() && l_iDelta != 0) m_oRun.f_AddCounter(l_strName, l_iDelta);
    } else if (l_strType == toms::story_action::g_pszUnlockSkill) {
        // M9: a dialogue-granted skill (e.g. a side story's reward) -- same free-grant path as
        // Game::applyChapterGrants' own "skills" loop, just reachable from a choice instead of a
        // chapter's grants block.
        std::string l_strSkillId = l_jAction.value(toms::field::g_pszSkillId, std::string());
        if (!l_strSkillId.empty() && !m_oRun.f_HasSkill(l_strSkillId)) {
            auto l_itIt = m_oData.m_mapSkillDefs.find(l_strSkillId);
            int l_iCost = (l_itIt != m_oData.m_mapSkillDefs.end()) ? l_itIt->second.m_iCost : 0;
            m_oRun.f_UnlockSkill(l_strSkillId, l_iCost);
            std::string l_strName = l_itIt != m_oData.m_mapSkillDefs.end() ? m_oLocale.f_Field(l_itIt->second.m_jName) : l_strSkillId;
            m_oBus.f_Publish(toms::sAnnounce{m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszLearnedTitle), m_oLocale.f_Tr(toms::SKILL_TEXT::g_pszUnlockedPrefix) + l_strName});
        }
    } else if (l_strType == toms::story_action::g_pszSetSideStoryState) {
        // M9: side-story progress was tracked in RunStoryState (S3) but nothing ever wrote to it
        // until now -- a dialogue choice is the natural place a side story actually resolves.
        std::string l_strSideStoryId = l_jAction.value(toms::field::g_pszSideStoryId, std::string());
        std::string l_strState = l_jAction.value(toms::field::g_pszState, std::string());
        if (!l_strSideStoryId.empty() && !l_strState.empty()) m_oRun.f_SetSideStoryState(l_strSideStoryId, l_strState);
    }
}

// S4: applies a chapter's `grants` exactly once -- see the declaration in game.h for why this
// exists at all (nothing has ever read a chapter file at runtime before this).
void toms::cStorySystem::f_ApplyChapterGrants(const std::string& l_strChapterId) {
    if (l_strChapterId.empty()) return;
    std::string l_strGrantedFlag = "_chapter_granted." + l_strChapterId;
    if (m_oRun.f_Flag(l_strGrantedFlag)) return;   // idempotent: revisiting ch_01's floors must not re-grant
    nlohmann::json l_jCh = f_ReadJsonFile(m_oArt.f_PathFor(toms::pattern::g_pszChapter, l_strChapterId));
    if (!l_jCh.is_object() || !l_jCh.contains(toms::field::g_pszGrants) || !l_jCh[toms::field::g_pszGrants].is_object()) {
        // No chapter file yet (ch_04+, per S3's own scope) -- mark it granted anyway so the moment
        // that content DOES land, its grants apply from a fresh chapter entry, not retroactively
        // mid-chapter the session it happens to be authored.
        m_oRun.f_SetFlag(l_strGrantedFlag);
        return;
    }
    auto& l_jGrants = l_jCh[toms::field::g_pszGrants];
    if (l_jGrants.contains(toms::field::g_pszSkillPoints) && l_jGrants[toms::field::g_pszSkillPoints].is_number_integer())
        m_oRun.f_AddSkillPoints(l_jGrants[toms::field::g_pszSkillPoints].get<int>());
    if (l_jGrants.contains(toms::field::g_pszSkills) && l_jGrants[toms::field::g_pszSkills].is_array()) {
        for (auto& l_jS : l_jGrants[toms::field::g_pszSkills]) {
            if (!l_jS.is_string()) continue;
            std::string l_strSkillId = l_jS.get<std::string>();
            auto l_itIt = m_oData.m_mapSkillDefs.find(l_strSkillId);
            int l_iCost = (l_itIt != m_oData.m_mapSkillDefs.end()) ? l_itIt->second.m_iCost : 0;   // chapter grants are free either way
            if (!m_oRun.f_HasSkill(l_strSkillId)) {
                m_oRun.f_UnlockSkill(l_strSkillId, l_iCost);
                std::string l_strName = l_itIt != m_oData.m_mapSkillDefs.end() ? m_oLocale.f_Field(l_itIt->second.m_jName) : l_strSkillId;
                m_oBus.f_Publish(toms::sNotify{m_oLocale.f_Tr(toms::SKILL_TEXT::g_pszUnlockedPrefix) + l_strName});   // (a chapter's start: a passing line, not a dialog)
            }
        }
    }
    // S5: forge blueprints -- meta scope (survives rebirth, see MetaSaveData::forgeRecipesKnown),
    // unlike skills above which are run-scoped. Dedup by hand: this is a plain vector, not a set,
    // matching the shape section 8's rebirth table already implies for it (a small, append-mostly
    // list), and applyChapterGrants can't assume it will only ever run once per recipe across a
    // whole *cycle* the way run flags can.
    if (l_jGrants.contains(toms::field::g_pszForgeRecipes) && l_jGrants[toms::field::g_pszForgeRecipes].is_array()) {
        for (auto& l_jR : l_jGrants[toms::field::g_pszForgeRecipes]) {
            if (!l_jR.is_string()) continue;
            std::string l_strRecipeId = l_jR.get<std::string>();
            if (std::find(m_oMeta.m_vForgeRecipesKnown.begin(), m_oMeta.m_vForgeRecipesKnown.end(), l_strRecipeId)
                == m_oMeta.m_vForgeRecipesKnown.end()) {
                m_oMeta.m_vForgeRecipesKnown.push_back(l_strRecipeId);
                auto l_itFit = m_oData.m_mapForgeDefs.find(l_strRecipeId);
                std::string l_strName = l_itFit != m_oData.m_mapForgeDefs.end() ? m_oLocale.f_Field(l_itFit->second.m_jName) : l_strRecipeId;
                m_oBus.f_Publish(toms::sNotify{m_oLocale.f_Tr(toms::FORGE_TEXT::g_pszRecipeLearnedPrefix) + l_strName});   // (a chapter's start: a passing line)
            }
        }
    }
    // hub/unlocks: recorded as run flags so a later phase (the hub NPC, the forge, gated dialogue)
    // can read them the moment it exists, same "wire the data even if nothing consumes it yet"
    // pattern this project used for mission/equipment content before their own UIs landed.
    for (const char* l_pszKey : {toms::field::g_pszHub, toms::field::g_pszUnlocks}) {
        if (l_jGrants.contains(l_pszKey) && l_jGrants[l_pszKey].is_array())
            for (auto& l_jU : l_jGrants[l_pszKey]) if (l_jU.is_string()) m_oRun.f_SetFlag(l_jU.get<std::string>());
    }
    m_oRun.f_SetFlag(l_strGrantedFlag);
}
