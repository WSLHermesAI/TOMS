// game_auto.cpp -- the game and auto-play (docs/gameplay/34 §3, §8; auto_pilot.h, auto_panel.h): each update the pilot
// is shown what a player would see (the screen, the floor, the hero, the battle) and its one command is carried out by
// the game's own rules, as a player's input; when it stops, its result is written. The Auto-play panel's events.
#include "game.h"
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_names.h"    // toms::item_type, toms::key_prefix
#include "game_internal.h"
#include "map_objects.h"

#include <filesystem>
#include <fstream>

// ---- the panel (F7): made once, with the game's data (game_assets.cpp)
void cGame::f_SetUpAutoPanel() {
    m_oAutoPanel.f_SetPresets(toms::game_detail::f_ReadJsonFile(m_oArt.f_PathOf(toms::key::g_pszDataAutoplay)));
    m_oAutoPanel.f_SetOnStart([this](const toms::sAutoProfile& l_oP) { f_AutoBegin(l_oP, std::string(), false); });
    m_oAutoPanel.f_SetOnStop([this]() { m_oAutoPilot.f_Stop("stopped by hand"); });
    m_oAutoPanel.f_SetOnSpeed([this](float l_fSpeed) { m_oAutoPilot.f_MutableProfile().m_fSpeed = l_fSpeed; });
    m_bAutoPanelSet = true;
}

void cGame::f_DrawAutoPanel() {
    if (!m_bAutoPanelSet) return;
    toms::sAutoPanelFrame l_oF;
    l_oF.m_bRunning = m_oAutoPilot.f_Running();
    l_oF.m_strStop = m_oAutoPilot.f_StopReason();
    l_oF.m_strGoal = m_oAutoPilot.f_Running() ? m_oAutoPilot.f_Goal() : std::string();
    l_oF.m_strFloor = m_oSt.m_strId;
    const nlohmann::json l_jR = m_oAutoPilot.f_ResultJson();
    l_oF.m_iGameMs = l_jR[toms::field::g_pszResult].value(toms::field::g_pszGameMs, 0);
    l_oF.m_iFights = m_oAutoPilot.f_Fights();
    l_oF.m_iMaxFloor = m_oAutoPilot.f_MaxFloor();
    l_oF.m_iDetour = m_oAutoPilot.f_DetourLimit();
    l_oF.m_fSpeed = m_oAutoPilot.f_Profile().m_fSpeed;
    l_oF.m_pLog = &m_oAutoPilot.f_Log();
    l_oF.m_strAssetDir = m_strDataDir;
    m_oAutoPanel.f_Draw(l_oF);
}

bool cGame::f_AutoBegin(const toms::sAutoProfile& l_oP, const std::string& l_strOutDir, bool l_bNewGame) {
    m_strAutoOut = l_strOutDir;
    m_bAutoWritten = false;
    m_iAutoFlushMs = 0;
    if (l_bNewGame || m_oTitle.f_IsOpen()) m_oUi.f_NewGame(-1);   // a run of its own: no save slot, nothing written
    m_oMover.f_Cancel();
    m_bAutoWasFighting = m_oCs.m_bActive;
    m_bAutoWasWon = m_oCs.m_bWon;
    m_iAutoDeaths = m_oRun.f_DeathsTotal();
    m_oAutoPilot.f_Start(l_oP);
    return true;
}

// ---- each update
void cGame::f_AutoUpdate(int l_iDtMs) {
    if (!m_oAutoPilot.f_Running()) {
        if (m_oAutoPilot.f_Done() && !m_bAutoWritten) f_AutoWriteResult();
        return;
    }
    toms::sAutoView l_oV;
    f_AutoBuildView(l_oV);
    const toms::sAutoCmd l_oC = m_oAutoPilot.f_Step(l_oV, l_iDtMs);
    if (m_oAutoPilot.f_Running()) {
        f_AutoApply(l_oC);
        if ((m_iAutoFlushMs += l_iDtMs) >= 60000) f_AutoWriteResult(false);   // the files so far, each game minute
    } else f_AutoWriteResult();
}

void cGame::f_AutoBuildView(toms::sAutoView& l_oV) {
    using toms::eAutoScreen;
    // the screen (in the order Enter answers them: game_session.cpp f_KeysConfirm)
    if (f_EndingActive()) l_oV.m_eScreen = eAutoScreen::Ending;
    else if (m_oTitle.f_IsOpen()) l_oV.m_eScreen = eAutoScreen::Title;
    else if (f_NoticeOpen()) l_oV.m_eScreen = eAutoScreen::Notice;
    else if (f_PlayerMenuOpen()) l_oV.m_eScreen = eAutoScreen::Menu;
    else if (f_StairsConfirmOpen()) { l_oV.m_eScreen = eAutoScreen::StairsConfirm; l_oV.m_bStairsUp = m_oTravel.m_bStairsConfirmIsUp; }
    else if (f_MiniGameOpen()) l_oV.m_eScreen = eAutoScreen::MiniGame;
    else if (m_oCs.m_bWon) l_oV.m_eScreen = eAutoScreen::Victory;
    else if (m_oCs.m_bActive) l_oV.m_eScreen = eAutoScreen::Battle;
    else if (m_oDlg.m_bInDialogue) { l_oV.m_eScreen = eAutoScreen::Dialogue; l_oV.m_iChoices = (int)m_oDlg.m_vDlgChoices.size(); }
    else if (f_StoreModal()) l_oV.m_eScreen = eAutoScreen::Store;
    else if (f_StageSelectOpen() || f_ModalActive()) l_oV.m_eScreen = eAutoScreen::Other;
    // a fight's end: won (its rising edge) or lost (over, not won)
    l_oV.m_bWon = m_oCs.m_bWon && !m_bAutoWasWon;
    l_oV.m_bLost = m_oRun.f_DeathsTotal() > m_iAutoDeaths;   // (a monster that fled is not a loss)
    m_iAutoDeaths = m_oRun.f_DeathsTotal();
    // the hero
    toms::sAutoHero& l_oH = l_oV.m_oHero;
    l_oH.m_iX = m_oPl.m_iX; l_oH.m_iY = m_oPl.m_iY;
    l_oH.m_iHp = m_oPl.m_iHp; l_oH.m_iMaxHp = m_oProgress.f_EffectiveMaxHp();
    l_oH.m_iAtk = m_oProgress.f_EffectiveAtk(); l_oH.m_iDef = m_oProgress.f_EffectiveDef();
    l_oH.m_iLv = m_oPl.m_iLv; l_oH.m_iExp = m_oPl.m_iExp; l_oH.m_iGold = m_oPl.m_iGold;
    l_oH.m_iMp = m_oProgress.f_Mp(); l_oH.m_iMaxMp = m_oProgress.f_MaxMp(); l_oH.m_iCrystals = m_oPl.m_iCrystals;
    l_oH.m_strWeapon = m_oGear.f_Equipped().m_strWeaponId; l_oH.m_strArmor = m_oGear.f_Equipped().m_strArmorId; l_oH.m_strTalent = m_oGear.f_Equipped().m_strTalentId;
    l_oH.m_vInv = m_oPl.m_vInv;   // (a gate's key is a bag item; the door keys are counters)
    l_oH.m_vInv.insert(l_oH.m_vInv.end(), (size_t)std::max(0, m_oPl.m_iKeyYellow), toms::field::g_pszKeyYellow);
    l_oH.m_vInv.insert(l_oH.m_vInv.end(), (size_t)std::max(0, m_oPl.m_iKeyBlue), toms::field::g_pszKeyBlue);
    l_oH.m_vInv.insert(l_oH.m_vInv.end(), (size_t)std::max(0, m_oPl.m_iKeyRed), toms::field::g_pszKeyRed);
    for (const std::string& l_strId : m_oPl.m_vInv) {
        if (m_oItems.f_Type(l_strId) != toms::item_type::g_pszConsumable || !m_oItems.f_WarpTo(l_strId).empty()) continue;
        const nlohmann::json& l_jS = m_oItems.f_Stats(l_strId);
        if (!l_jS.is_object() || l_jS.empty()) continue;
        const bool l_bStat = l_jS.contains(toms::field::g_pszAtk) || l_jS.contains(toms::field::g_pszDef) || l_jS.contains(toms::field::g_pszMaxhp) || l_jS.contains(toms::field::g_pszExp);
        if (!l_bStat && l_jS.contains(toms::field::g_pszHp)) l_oH.m_mapHeal[l_strId] = l_jS.value(toms::field::g_pszHp, 0);   // a potion
        else if (l_bStat && std::find(l_oH.m_vStatItems.begin(), l_oH.m_vStatItems.end(), l_strId) == l_oH.m_vStatItems.end()) l_oH.m_vStatItems.push_back(l_strId);
    }
    // the floor (only while walking)
    if (l_oV.m_eScreen == eAutoScreen::None) {
        toms::sAutoFloor& l_oF = l_oV.m_oFloor;
        l_oF.m_strId = m_oSt.m_strId;
        l_oF.m_iN = m_oSt.m_iIndex;
        l_oF.m_iH = (int)m_oSt.m_vTiles.size();
        for (const std::string& l_strRow : m_oSt.m_vTiles) l_oF.m_iW = std::max(l_oF.m_iW, (int)l_strRow.size());
        l_oF.m_vWall.assign((size_t)(l_oF.m_iW * l_oF.m_iH), 0);
        for (int l_iY = 0; l_iY < l_oF.m_iH; l_iY++)
            for (int l_iX = 0; l_iX < l_oF.m_iW; l_iX++) {
                const char l_cC = m_oSt.f_At(l_iX, l_iY);
                if (l_cC == '#') { l_oF.m_vWall[(size_t)(l_iY * l_oF.m_iW + l_iX)] = 1; continue; }
                const char* l_pszKey = l_cC == 'y' ? toms::field::g_pszKeyYellow : l_cC == 'b' ? toms::field::g_pszKeyBlue : l_cC == 'r' ? toms::field::g_pszKeyRed : nullptr;
                if (!l_pszKey) continue;
                toms::sAutoThing l_oT;   // a door: its tile; its key
                l_oT.m_eKind = toms::eAutoThing::Door; l_oT.m_iX = l_iX; l_oT.m_iY = l_iY; l_oT.m_strId = l_pszKey;
                l_oF.m_vThings.push_back(l_oT);
            }
        for (const auto& l_spO : m_oFloor.f_Objects()) {
            const sEntity* l_pE = l_spO->f_Entity();
            if (!l_pE || l_pE->m_bConsumed) continue;
            toms::sAutoThing l_oT;
            l_oT.m_iX = l_pE->m_iX; l_oT.m_iY = l_pE->m_iY; l_oT.m_iW = l_pE->m_oFp.m_iW; l_oT.m_iH = l_pE->m_oFp.m_iH;
            l_oT.m_strId = l_pE->m_strId;
            const cMapObject* l_pO = l_spO.get();
            if (dynamic_cast<const cMonsterObject*>(l_pO)) {
                l_oT.m_eKind = toms::eAutoThing::Monster;
                const auto l_it = m_oData.m_mapEnemyTpl.find(l_pE->m_strId);
                if (l_it != m_oData.m_mapEnemyTpl.end() && l_it->second.is_object()) {
                    const nlohmann::json& l_jE = l_it->second;
                    l_oT.m_iHp = l_jE.value(toms::field::g_pszHp, 0); l_oT.m_iAtk = l_jE.value(toms::field::g_pszAtk, 0); l_oT.m_iDef = l_jE.value(toms::field::g_pszDef, 0);
                    l_oT.m_iExp = l_jE.value(toms::field::g_pszExp, 0); l_oT.m_iIntervalMs = l_jE.value(toms::field::g_pszAtkIntervalMs, 4000);
                    l_oT.m_bBoss = l_jE.value(toms::field::g_pszBoss, false);
                }
            } else if (dynamic_cast<const cItemObject*>(l_pO)) {
                if (m_oItems.f_Type(l_pE->m_strId) == toms::item_type::g_pszSpring) continue;   // it stays: not a goal
                l_oT.m_eKind = l_pE->m_strId.rfind(toms::key_prefix::g_pszKeyItem, 0) == 0 ? toms::eAutoThing::Key : toms::eAutoThing::Item;
            } else if (dynamic_cast<const cEventObject*>(l_pO)) l_oT.m_eKind = toms::eAutoThing::Event;
            else if (dynamic_cast<const cNpcObject*>(l_pO)) l_oT.m_eKind = toms::eAutoThing::Npc;
            else if (dynamic_cast<const cGateObject*>(l_pO)) l_oT.m_eKind = toms::eAutoThing::Gate;
            else if (dynamic_cast<const cCageObject*>(l_pO)) l_oT.m_eKind = toms::eAutoThing::Cage;
            else continue;   // (doors from their tiles above; stairs below)
            l_oF.m_vThings.push_back(l_oT);
        }
        for (const toms::sStairLink& l_oS : m_oSt.m_vStairs) {
            if (l_oS.m_iX < 0 || l_oS.m_strTo.empty()) continue;
            toms::sAutoThing l_oT;
            l_oT.m_eKind = l_oS.m_bUp ? toms::eAutoThing::StairsUp : toms::eAutoThing::StairsDown;
            l_oT.m_iX = l_oS.m_iX; l_oT.m_iY = l_oS.m_iY; l_oT.m_strId = l_oS.m_strTo;
            l_oT.m_bLocked = m_oFloorRules.f_StairLocked(l_oS);
            l_oF.m_vThings.push_back(l_oT);
        }
    }
    if (l_oV.m_eScreen == eAutoScreen::Battle) m_oBattleSys.f_AutoView(l_oV.m_oBattle);
    m_bAutoWasFighting = m_oCs.m_bActive;
    m_bAutoWasWon = m_oCs.m_bWon;
}

void cGame::f_AutoApply(const toms::sAutoCmd& l_oC) {
    using toms::eAutoCmd;
    switch (l_oC.m_eKind) {
        case eAutoCmd::None: break;
        case eAutoCmd::Step: {
            m_oMover.f_Cancel();
            if (m_oAutoPilot.f_Profile().m_bOpenGates) {   // a gate an event opens counts as open: its key given (Q188)
                const int l_iX = m_oPl.m_iX + l_oC.m_iDx, l_iY = m_oPl.m_iY + l_oC.m_iDy;
                for (const auto& l_spO : m_oFloor.f_Objects()) {
                    const sEntity* l_pE = l_spO->f_Entity();
                    if (!l_pE || l_pE->m_bConsumed || l_pE->m_iX != l_iX || l_pE->m_iY != l_iY || !dynamic_cast<const cGateObject*>(l_spO.get())) continue;
                    if (std::find(m_oPl.m_vInv.begin(), m_oPl.m_vInv.end(), l_pE->m_strId) == m_oPl.m_vInv.end()) m_oPl.m_vInv.push_back(l_pE->m_strId);
                }
            }
            m_oFloorRules.f_MovePlayer(l_oC.m_iDx, l_oC.m_iDy);
            break;
        }
        case eAutoCmd::Confirm:
            if (f_NoticeOpen()) f_DismissNotice();
            else if (f_PlayerMenuOpen()) f_ClosePlayerMenu();
            else if (f_StairsConfirmOpen()) f_ConfirmStageTransition();
            else if (m_oCs.m_bWon) f_DismissVictory();
            else if (m_oDlg.m_bInDialogue) f_ChooseDialogue(f_DialogueSel());
            else if (!f_ModalActive()) f_Interact();
            break;
        case eAutoCmd::Cancel:
            if (f_MiniGameOpen()) f_CloseMiniGame();
            else if (f_StoreModal()) f_StoreKey(27);
            else if (f_StairsConfirmOpen()) f_CancelStageTransition();
            else if (f_StageSelectOpen()) f_CloseStageSelect();
            else if (f_PlayerMenuOpen()) f_ClosePlayerMenu();
            break;
        case eAutoCmd::Choose:
            if (m_oDlg.m_bInDialogue) f_ChooseDialogue(l_oC.m_iArg);
            break;
        case eAutoCmd::UseItem: {   // as the bag's Use (game_ui_system_menu.cpp): its last copy
            auto l_it = std::find(m_oPl.m_vInv.rbegin(), m_oPl.m_vInv.rend(), l_oC.m_strItem);
            if (l_it == m_oPl.m_vInv.rend()) break;
            m_oPl.m_vInv.erase(std::next(l_it).base());
            m_oStory.f_ApplyItem(l_oC.m_strItem);
            m_oBus.f_Publish(toms::sProgressChanged{});
            break;
        }
        case eAutoCmd::Attack: m_oBattleSys.f_AutoAttack(l_oC.m_bOk); break;
        case eAutoCmd::Answer: m_oBattleSys.f_AutoAnswer(l_oC.m_bOk); break;
        case eAutoCmd::Guard: m_oBattleSys.f_BattleTapDefense(); break;
        case eAutoCmd::MoveCell: m_oBattleSys.f_BattleMoveToCell(l_oC.m_iArg); break;
        case eAutoCmd::SkillPlay: m_oBattleSys.f_AutoSkillPlay(l_oC.m_bOk); break;
    }
}

// ---- the result (docs/gameplay/34 §6.1): result.json (the settings it ran with and what happened) and run.txt
void cGame::f_AutoWriteResult(bool l_bFinal) {
    if (l_bFinal) m_bAutoWritten = true;
    m_iAutoFlushMs = 0;
    if (m_strAutoOut.empty()) return;
    namespace fs = std::filesystem;
    std::error_code l_oEc;
    fs::create_directories(m_strAutoOut, l_oEc);
    nlohmann::json l_jR = m_oAutoPilot.f_ResultJson();
    l_jR[toms::field::g_pszVersion] = 1;   // the result file's own version
    l_jR[toms::field::g_pszGame] = m_strVersionLabel;
    {
        std::ofstream l_oF(fs::path(m_strAutoOut) / "result.json");   // name-ok (an output file, read by auto_panel.cpp)
        l_oF << l_jR.dump(1);
    }
    std::ofstream l_oT(fs::path(m_strAutoOut) / "run.txt");   // name-ok (an output file: the run as text)
    for (const std::string& l_strL : m_oAutoPilot.f_Log()) l_oT << l_strL << "\n";
    if (l_bFinal) std::fprintf(stderr, "[autoplay] %s: %s\n", m_strAutoOut.c_str(), m_oAutoPilot.f_StopReason().c_str());
}
