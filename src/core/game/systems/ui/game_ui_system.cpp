// game_ui_system.cpp -- see game_ui_system.h: the frame's UI state put together, the buttons given out, the menu's rows and the
// small texts every screen asks for. The screens themselves: game_ui_system/*_ui.h.
#include "game_ui_system.h"

#include "controls_screen.h"
#include "Audio.h"
#include "art_styles.h"
#include "atlas_file.h"
#include "battle_rules.h"
#include "battle_signals.h"
#include "battle_state.h"
#include "battle_system.h"
#include "battle_tuning.h"
#include "dialogue_state.h"
#include "event_bus.h"
#include "field_keys.h"
#include "file_gate.h"
#include "floor_rules.h"
#include "floor_table.h"
#include "game.h"
#include "game_art.h"
#include "game_helpers.h"
#include "game_names.h"
#include "game_settings.h"
#include "game_ui_system/battle_ui.h"
#include "game_ui_system/player_menu_ui.h"
#include "game_ui_system/screens_ui.h"
#include "game_ui_system/system_page_ui.h"
#include "game_ui_system/title_ui.h"
#include "game_ui_system/touch_play_ui.h"
#include "hero_mover.h"
#include "hero_progress.h"
#include "item_book.h"
#include "localization.h"
#include "magic_book.h"
#include "main_screen_node.h"
#include "menu_rows.h"
#include "menu_state.h"
#include "mini_game_state.h"
#include "overlays.h"
#include "owned_gear.h"
#include "play_type.h"
#include "player_stats.h"
#include "res_keys.h"
#include "run_state.h"
#include "save_system.h"
#include "shop_state.h"
#include "sprite_sheet.h"
#include "story_system.h"
#include "text_keys.h"
#include "title_screen.h"
#include "tower_state.h"
#include "town_work.h"
#include "travel_state.h"
#include "ui_names.h"
#include "ui_signals.h"
#include "ui_state.h"

#include <json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

using namespace toms::game_detail;

toms::cGameUi::cGameUi(const sData& l_oD)
    : sGameUiData(l_oD), m_upTouchUi(std::make_unique<cTouchPlayUi>(l_oD)), m_upBattleUi(std::make_unique<cBattleUi>(l_oD, *this, *m_upTouchUi)),
      m_upTitleUi(std::make_unique<cTitleUi>(l_oD, *this)), m_upScreensUi(std::make_unique<cScreensUi>(l_oD, *this)),
      m_upSystemPage(std::make_unique<cSystemPageUi>(l_oD, *this)), m_upPlayerMenu(std::make_unique<cPlayerMenuUi>(l_oD, *this, *m_upSystemPage)) {}

toms::cGameUi::~cGameUi() = default;

// S5/S6: the Main page's row order/count, re-derived fresh every call from the two conditional
// flags (see their declaration in game.h for why this replaced a hardcoded "forgeOn ? 5 : 4"
// the moment a second conditional row existed) -- the one function draw and every input handler
// below share, so they can never disagree about which row index opens which page.
std::vector<cGame::eMainMenuRow> toms::cGameUi::f_MainMenuOrder() const {
    std::vector<eMainMenuRow> l_vRows = { eMainMenuRow::Store, eMainMenuRow::Skills };
    if (f_ForgeMenuUnlocked()) l_vRows.push_back(eMainMenuRow::Forge);
    if (f_HubMenuUnlocked())   l_vRows.push_back(eMainMenuRow::Village);
    l_vRows.push_back(eMainMenuRow::Save);
    l_vRows.push_back(eMainMenuRow::Settings);
    l_vRows.push_back(eMainMenuRow::Controls);
    if (m_oFileGate.f_DebugOn(toms::field::g_pszSystemDebugPage)) l_vRows.push_back(eMainMenuRow::Debug);   // the gameplay test switches (debug.json)
    if (m_oMenuState.m_bFullscreenAvailable) l_vRows.push_back(eMainMenuRow::Fullscreen);   // not on Android: always full screen
    if (m_oTower.m_oClimb.m_bOn) l_vRows.push_back(eMainMenuRow::GiveUp);   // a climb: back to the main screen at any time (docs/gameplay/30 §5)
    l_vRows.push_back(eMainMenuRow::BackToTitle);
    return l_vRows;
}

// The page images are named as seen from assets/media/ui/, where the .rml documents are.
std::string toms::cGameUi::f_UiSpritesheet() const {
    if (m_oSprites.m_oSpriteAtlas.m_vPages.empty()) return std::string();
    const std::string l_strDir = m_oSprites.m_iLoadedArtStyle > 0 ? "../styles/" + m_oSprites.m_vArtStyles[m_oSprites.m_iLoadedArtStyle].m_strId + "/atlas/" : "../atlas/";
    return toms::f_RmlSpritesheets(m_oSprites.m_oSpriteAtlas, l_strDir);
}

std::vector<std::string> toms::cGameUi::f_MissingUiSprites() const {
    std::vector<std::string> l_vNames(g_arrSPRITEORDER, g_arrSPRITEORDER + g_iNSPRITES);
    for (const auto& l_pairKv : m_oItems.f_All()) l_vNames.push_back(l_pairKv.second.value(toms::field::g_pszSprite, std::string()));

    std::vector<std::string> l_vMissing;
    for (std::string l_strN : l_vNames) {
        if (l_strN.empty()) continue;
        if (l_strN.size() > 4 && l_strN.compare(l_strN.size() - 4, 4, ".png") == 0) l_strN.resize(l_strN.size() - 4);
        if (!m_oSprites.m_oSpriteAtlas.f_Find(l_strN) && std::find(l_vMissing.begin(), l_vMissing.end(), l_strN) == l_vMissing.end()) l_vMissing.push_back(l_strN);
    }
    return l_vMissing;
}

std::string toms::cGameUi::f_ArtStyleName(int l_iIdx) const {
    if (l_iIdx <= 0 || l_iIdx >= (int)m_oSprites.m_vArtStyles.size()) return m_oLocale.f_Tr(toms::SETTINGS_TEXT::g_pszStyleOriginal);
    return m_oLocale.f_Field(m_oSprites.m_vArtStyles[l_iIdx].m_jName);
}

// The Settings pages' art style section (none when only the original art exists). `selected` is
// the highlighted style index (out of range = none). The chosen style is ticked; while it is not
// the one in use (chosen during a run), its row says it applies back on the title screen.
void toms::cGameUi::f_AppendArtStyleRows(std::vector<toms::sUiRow>& l_vRows, int l_iSelected) const {
    if (m_oSprites.m_vArtStyles.size() < 2) return;
    const int l_iChosen = f_ChosenArtStyle();
    for (int l_iI = 0; l_iI < (int)m_oSprites.m_vArtStyles.size(); l_iI++) {
        toms::sUiRow l_oR;
        if (l_iI == 0) l_oR.m_strSection = m_oLocale.f_Tr(toms::SETTINGS_TEXT::g_pszStyleSection);
        l_oR.m_strLabel = std::string(l_iI == l_iChosen ? "[x] " : "[ ] ") + f_ArtStyleName(l_iI);
        if (l_iI == l_iChosen && l_iChosen != m_oSprites.m_iLoadedArtStyle) l_oR.m_strSub = m_oLocale.f_Tr(toms::SETTINGS_TEXT::g_pszStylePending);
        l_oR.m_bSelected = l_iI == l_iSelected;
        l_vRows.push_back(l_oR);
    }
}

std::string toms::cGameUi::f_ItemSprite(const std::string& l_strId) const {
    auto l_itIt = m_oItems.f_All().find(l_strId);
    return m_oArt.f_UiSprite(l_itIt == m_oItems.f_All().end() ? "coin" : l_itIt->second.value(toms::field::g_pszSprite, std::string("coin.png")));
}

std::string toms::cGameUi::f_ItemEffectSummary(const std::string& l_strId) const {
    // "HP +40 • ATK +1 • STR +2": the item's stats (data/items.json), in a fixed order, then the
    // attributes of data/stats.json by their short names.
    const nlohmann::json& l_jEff = m_oItems.f_Stats(l_strId);
    std::vector<std::string> l_vParts;
    auto l_fnAdd = [&](const std::string& l_strKey, const std::string& l_strLabel) {
        if (l_jEff.contains(l_strKey) && l_jEff[l_strKey].is_number()) {
            int l_iV = l_jEff[l_strKey].get<int>();
            if (l_iV == 0 && m_oProgress.f_IsGearType(m_oItems.f_Type(l_strId))) return;   // a worn piece's "atk: 0" says nothing
            l_vParts.push_back(l_strLabel + (l_iV >= 0 ? " +" : " ") + std::to_string(l_iV));
        }
    };
    l_fnAdd(toms::field::g_pszHp, "HP"); l_fnAdd(toms::field::g_pszMaxhp, "Max HP"); l_fnAdd(toms::field::g_pszAtk, "ATK"); l_fnAdd(toms::field::g_pszDef, "DEF");
    l_fnAdd(toms::field::g_pszExp, "EXP"); l_fnAdd(toms::field::g_pszGold, m_oLocale.f_Tr(toms::STATUS_TEXT::g_pszGold));
    for (const char* l_pszK : {toms::field::g_pszKeyYellow, toms::field::g_pszKeyBlue, toms::field::g_pszKeyRed}) l_fnAdd(l_pszK, m_oItems.f_Name(l_pszK, m_oLocale));
    for (const sAttrDef& l_oA : m_oStats.f_Defs()) l_fnAdd(l_oA.m_strId, l_oA.m_strShortName);
    if (l_jEff.contains(toms::field::g_pszWarp)) l_vParts.push_back("Warp");
    if (l_vParts.empty() && m_oItems.f_Type(l_strId) != toms::field::g_pszWeapon) l_vParts.push_back(m_oLocale.f_Tr(toms::INVENTORY_TEXT::g_pszNoEffect));
    std::string l_strOut;
    for (size_t l_nI = 0; l_nI < l_vParts.size(); ++l_nI) l_strOut += (l_nI ? " • " : "") + l_vParts[l_nI];
    return l_strOut;
}

std::string toms::cGameUi::f_WeaponDamageFrom(const std::string& l_strId) const {
    if (m_oItems.f_Type(l_strId) != toms::field::g_pszWeapon) return {};
    const auto l_vFrom = m_oStats.f_DamageFrom(l_strId);
    std::string l_strOut;
    bool l_bEqual = l_vFrom.size() == 2;
    for (const auto& [l_pA, l_fPer] : l_vFrom) {
        l_strOut += (l_strOut.empty() ? "" : m_oLocale.f_Tr(toms::ATTR_GUIDE_TEXT::g_pszDamageAnd)) + l_pA->m_strShortName + "\xC2\xA0" + m_oLocale.f_Tr(l_pA->m_strNameKey);   // (a space no line breaks at)
        l_bEqual = l_bEqual && l_fPer == l_vFrom.front().second;
    }
    return l_bEqual ? f_TrParam(m_oLocale.f_Tr(toms::ATTR_GUIDE_TEXT::g_pszDamageHalf), toms::field::g_pszX, l_strOut) : l_strOut;
}

void toms::cGameUi::f_BuildUiState(toms::sUiState& l_oU) const {
    l_oU = toms::sUiState{};
    m_oControlsScreen.f_Build(l_oU.m_oControls);   // Settings > Controls, over the title or the player menu (docs/gameplay/46)

    // ---- title (the boot screen takes the whole screen) ----
    if (m_oTitle.f_IsOpen()) {
        m_upTitleUi->f_Build(l_oU.m_oTitle);
        return;
    }
    if (m_oOverlays.f_EndingActive()) {   // (also takes the whole screen)
        m_upScreensUi->f_Ending(l_oU.m_oEnding);
        return;
    }

    // Which scene is up -- the same precedence Game::draw() uses for the world.
    const bool l_bShowStore = m_oOverlays.f_StoreModal();
    const bool l_bShowBattle = !l_bShowStore && (m_iHideMask & 1) == 0 && (m_oCs.m_bActive || m_oCs.m_bWon || m_oCs.m_iResultPauseMs > 0);
    const bool l_bShowTalk = !l_bShowStore && !l_bShowBattle && (m_iHideMask & 2) == 0 && m_oOverlays.f_TalkShown();   // (after a news dialog's OK)
    const bool l_bNews = m_oOverlays.f_NewsOpen();   // alone in the middle: the other boxes wait for its OK
    const bool l_bShowWalk = !l_bShowStore && !l_bShowBattle && !l_bShowTalk;

    if (!m_oWork.f_On()) f_FillMainUi(l_oU.m_oMain);   // the main screen, a climb's tally, the no-stamina box (docs/gameplay/27 §6); not behind the town's board or a job
    if (l_bShowWalk) {
        m_upScreensUi->f_Hud(l_oU.m_oHud);
        if (m_oTravel.m_bStairsConfirmOpen && !l_bNews) m_upScreensUi->f_Stairs(l_oU.m_oStairs);
        if (m_oMenuState.m_bInGameMenuOpen) m_upPlayerMenu->f_Build(l_oU);
        if (m_oTravel.m_bStageSelectOpen) m_upScreensUi->f_StageSelect(l_oU.m_oStageSelect);
    }
    if (l_bShowBattle) m_upBattleUi->f_Build(l_oU.m_oBattle);
    if (m_oMiniGame.m_bOpen && !l_bNews) m_upScreensUi->f_MiniGame(l_oU.m_oMinigame);
    if (l_bShowTalk) m_upScreensUi->f_Dialogue(l_oU.m_oDialogue);
    if (m_oShop.m_bStoreOpen) m_upScreensUi->f_Store(l_oU.m_oStore);
    if (m_oShop.m_bStoreOpen && m_oShop.m_iDebugBuy >= 0 && !l_bNews) f_FillDebugBuy(l_oU.m_oStairs);
    m_oWork.f_Build(l_oU.m_oWork);   // the town's board, or a job (docs/gameplay/50)
    if (l_bNews) {
        l_oU.m_oNotice.m_bVisible = true;
        l_oU.m_oNotice.m_strTitle = m_oTravel.m_vNotices.front().m_strTitle;
        l_oU.m_oNotice.m_strBody = m_oTravel.m_vNotices.front().m_strBody;
        l_oU.m_oNotice.m_strOk = m_oLocale.f_Tr(toms::NOTICE_TEXT::g_pszOk);
    }
    if (m_oShop.m_bStoreUnlockDlg && !l_bNews) {
        l_oU.m_oStore.m_bUnlockedDialog = true;
        l_oU.m_oStore.m_strUnlockedTitle = m_oLocale.f_Tr(toms::STORE_TEXT::g_pszUnlockedTitle);
        l_oU.m_oStore.m_strUnlockedBody = m_oLocale.f_Tr(toms::STORE_TEXT::g_pszUnlockedBody);
        l_oU.m_oStore.m_strUnlockedOk = m_oLocale.f_Tr(toms::STORE_TEXT::g_pszConfirmHint);
    }

    // ---- always on top ----
    l_oU.m_oOverlay.m_bToast = m_oShop.m_iToastTimer > 0 && !m_oShop.m_strToastMsg.empty();
    l_oU.m_oOverlay.m_strToastText = m_oShop.m_strToastMsg;
    l_oU.m_oOverlay.m_bToastGood = m_oShop.m_strToastMsg == m_oShop.m_strToastGood;
    // The pick-up / level-up / event lines wait while the player menu is open: they would cover its
    // right side (they still time out). They wait for a news dialog too, their time held (f_Update).
    if (!m_oMenuState.m_bInGameMenuOpen && !l_bNews)
        for (const auto& l_pairN : m_vNotifications) l_oU.m_oOverlay.m_vNotifications.push_back(l_pairN.first);
    // the web: a floor or battle waiting for its files (docs/engine/26 §4.2): only the box, every other screen hidden
    if (m_oFileGate.f_GateShown()) {
        toms::sUiOverlay l_oKeep;
        m_oFileGate.f_BuildDownloadUi(l_oKeep);
        l_oU = toms::sUiState{};
        l_oU.m_oOverlay = l_oKeep;
    }
}

void toms::cGameUi::f_UiEvent(const std::string& l_strName, int l_iArg) {
    if (m_oFileGate.f_FileGateEvent(l_strName)) return;   // the download box's Retry / Back to the title (docs/engine/26 §4.2)
    if (m_oControlsScreen.f_Event(l_strName, l_iArg)) return;
    if (m_oWork.f_Event(l_strName, l_iArg)) return;   // the town's board and jobs (docs/gameplay/50)
    // ---- title ----
    if (l_strName == toms::ui::g_pszTitleRow)     { if (m_oTitle.f_IsOpen()) f_HandleTitleAction(m_oTitle.f_ClickRow(l_iArg)); return; }
    if (l_strName == toms::ui::g_pszTitleHover)   { if (m_oTitle.f_IsOpen()) m_oTitle.f_HoverRow(l_iArg); return; }
    if (l_strName == toms::ui::g_pszTitleBack)    { if (m_oTitle.f_IsOpen()) f_HandleTitleAction(m_oTitle.f_Cancel()); return; }
    if (l_strName == toms::ui::g_pszTitleConfirm) { 
        if (!m_oTitle.f_IsOpen()) return;   // (the first download's question has three answers: 1 high, 0 medium, 2 low)
        f_HandleTitleAction(m_oTitle.f_FirstQualityOpen() ? m_oTitle.f_AnswerFirstQuality(l_iArg == 1 ? 0 : l_iArg == 0 ? 1 : l_iArg) : m_oTitle.f_AnswerConfirm(l_iArg != 0));
        return;
    }
    // ---- the main screen (docs/gameplay/27 §6) ----
    if (l_strName.rfind(toms::ui::g_pszMainClimb, 0) == 0 || l_strName.rfind(toms::ui::g_pszMainTown, 0) == 0 || l_strName == toms::ui::g_pszMainStory || l_strName == toms::ui::g_pszMainChapter ||
        l_strName == toms::ui::g_pszMainBack || l_strName == toms::ui::g_pszMainVillage || l_strName == toms::ui::g_pszMainPlace ||
        l_strName == toms::ui::g_pszMainSmith || l_strName == toms::ui::g_pszMainConfirmYes || l_strName == toms::ui::g_pszMainConfirmNo ||
        l_strName == toms::ui::g_pszMainBag || l_strName == toms::ui::g_pszMainShop || l_strName == toms::ui::g_pszMainQuests ||
        l_strName == toms::ui::g_pszMainSoon || l_strName == toms::ui::g_pszMainPick || l_strName == toms::ui::g_pszTallyContinue ||
        l_strName == toms::ui::g_pszTallyHome || l_strName == toms::ui::g_pszStaminaHome || l_strName == toms::ui::g_pszStaminaWait) { f_MainEvent(l_strName, l_iArg); return; }
    // ---- ending ----
    if (l_strName == toms::ui::g_pszEndingRebirth) { if (m_oOverlays.f_EndingActive()) m_oStory.f_Rebirth(); return; }
    if (l_strName == toms::ui::g_pszEndingTitle)   { if (m_oOverlays.f_EndingActive()) m_oStory.f_DismissEndingScreen(); return; }
    if (l_strName == toms::ui::g_pszEndingDismiss) { if (m_oOverlays.f_EndingActive() && !m_oStory.f_RebirthOffered()) m_oStory.f_DismissEndingScreen(); return; }
    // ---- HUD buttons ----
    if (l_strName == toms::ui::g_pszHudMenu)      { if (!m_oOverlays.f_ModalActive()) { m_oMover.f_Cancel(); f_OpenPlayerMenu(); } return; }
    // ---- battle ----
    if (l_strName == toms::ui::g_pszBattleAttack)   { m_oBattleSys.f_BattleTapAttack(); return; }
    if (l_strName == toms::ui::g_pszMinigameTap)    { m_oStory.f_MiniGameTap(); return; }
    if (l_strName == toms::ui::g_pszMinigameClose)  { m_oStory.f_CloseMiniGame(); return; }
    if (l_strName == toms::ui::g_pszBattleDefend)   { m_oBattleSys.f_BattleTapDefense(); return; }
    // the command menu (docs/gameplay/41): a command, a row of its list, back; a monster tapped is the attack's target
    if (l_strName == toms::ui::g_pszBattleCmd)      { m_oBattleSys.f_Commands().f_PickMain(l_iArg); return; }
    if (l_strName == toms::ui::g_pszBattleCmdRow)   { m_oBattleSys.f_Commands().f_PickRow(l_iArg); return; }
    if (l_strName == toms::ui::g_pszBattleCmdFoe)   { m_oBattleSys.f_Commands().f_MarkFoe(l_iArg); return; }
    if (l_strName == toms::ui::g_pszBattleCmdConfirm) { m_oBattleSys.f_Commands().f_Confirm(); return; }
    if (l_strName == toms::ui::g_pszBattleCmdBack)  { m_oBattleSys.f_Commands().f_Back(); return; }
    if (l_strName == toms::ui::g_pszBattleTarget) {
        if (m_oBattleSys.f_Commands().f_Choosing()) m_oBattleSys.f_Commands().f_PickFoe(l_iArg);
        else m_oBattleSys.f_BattleSetTarget(l_iArg);
        return;
    }
    if (l_strName == toms::ui::g_pszBattleCell)     { m_oBattleSys.f_BattleMoveToCell(l_iArg); return; }
    if (l_strName == toms::ui::g_pszBattleContinue) { if (m_oCs.m_bWon) m_oBattleSys.f_DismissVictory(); return; }
    // ---- dialogue ----
    if (l_strName == toms::ui::g_pszDlgChoose)  { if (m_oDlg.m_bInDialogue && l_iArg >= 0 && l_iArg < (int)m_oDlg.m_vDlgChoices.size()) { m_oDlg.m_iDlgSel = l_iArg; m_oStory.f_ChooseDialogue(l_iArg); } return; }
    if (l_strName == toms::ui::g_pszDlgHover)   { if (m_oDlg.m_bInDialogue && l_iArg >= 0 && l_iArg < (int)m_oDlg.m_vDlgChoices.size()) m_oDlg.m_iDlgSel = l_iArg; return; }
    if (l_strName == toms::ui::g_pszDlgAdvance) { if (m_oDlg.m_bInDialogue) m_oStory.f_ChooseDialogue(m_oDlg.m_iDlgSel); return; }
    // ---- the player menu (player_menu.cpp) ----
    if (l_strName.rfind(toms::ui::g_pszPm, 0) == 0) { f_PlayerMenuEvent(l_strName, l_iArg); return; }
    // ---- store ----
    if (l_strName == toms::ui::g_pszStoreTab) {
        if (m_oShop.m_bStoreOpen && l_iArg >= 0 && l_iArg <= m_iStoreSellTab && l_iArg != m_oShop.m_iStoreTab) { m_oShop.m_iStoreTab = l_iArg; m_oShop.m_iStoreSel = 0; m_oAudio.f_Play(toms::key::g_pszSfxConfirmClick); }
        return;
    }
    if (l_strName == toms::ui::g_pszStoreHover) {
        const int l_iN = m_oShop.m_iStoreTab == m_iStoreSellTab ? (int)f_SellRows().size() : (int)f_StoreTabIndices().size();
        if (m_oShop.m_bStoreOpen && l_iArg >= 0 && l_iArg < l_iN) m_oShop.m_iStoreSel = l_iArg;
        return;
    }
    if (l_strName == toms::ui::g_pszStoreBuy) {
        if (m_oShop.m_bStoreOpen && m_oShop.m_iStoreTab == m_iStoreSellTab) { m_oShop.m_iStoreSel = l_iArg; f_SellItem(l_iArg); return; }   // docs/gameplay/30 §3
        const std::vector<int> l_vIdx = f_StoreTabIndices();
        if (m_oShop.m_bStoreOpen && l_iArg >= 0 && l_iArg < (int)l_vIdx.size()) { m_oShop.m_iStoreSel = l_iArg; f_BuyStoreItem(l_vIdx[l_iArg]); }
        return;
    }
    if (l_strName == toms::ui::g_pszStoreClose)       { if (m_oShop.m_bStoreOpen) f_CloseStore(); return; }
    if (l_strName == toms::ui::g_pszStoreUnlockedOk) { if (m_oShop.m_bStoreUnlockDlg) f_StoreKey(13); return; }
    // ---- in-game menu ----
    if (l_strName == toms::ui::g_pszMenuRow)     { if (m_oMenuState.m_bInGameMenuOpen && !m_oMenuState.m_bInGameLangConfirmOpen) { m_oMenuState.m_iInGameMenuSel = l_iArg; f_InGameMenuActivate(); } return; }
    if (l_strName == toms::ui::g_pszMenuHover)   { if (m_oMenuState.m_bInGameMenuOpen && !m_oMenuState.m_bInGameLangConfirmOpen) m_oMenuState.m_iInGameMenuSel = l_iArg; return; }
    if (l_strName == toms::ui::g_pszMenuClose)   { if (m_oMenuState.m_bInGameMenuOpen) f_InGameMenuBack(); return; }
    if (l_strName == toms::ui::g_pszMenuConfirm) { if (m_oMenuState.m_bInGameLangConfirmOpen) { m_oMenuState.m_bInGameLangConfirmYes = l_iArg != 0; f_InGameMenuActivate(); } return; }
    if (l_strName == toms::ui::g_pszNoticeOk) { m_oFloorRules.f_DismissNotice(); return; }
    // ---- stairs ----
    if (l_strName == toms::ui::g_pszStairs && m_oShop.m_iDebugBuy >= 0) { f_AnswerDebugBuy(l_iArg != 0); return; }
    if (l_strName == toms::ui::g_pszStairs) { if (m_oTravel.m_bStairsConfirmOpen) { m_oBus.f_Publish(sStairsAnswered{l_iArg != 0}); } return; }
    // ---- stage select ----
    if (l_strName == toms::ui::g_pszStagePick) {
        if (!m_oTravel.m_bStageSelectOpen || l_iArg < 0 || l_iArg >= (int)m_oTravel.m_vStageList.size()) return;
        const sStageInfo& l_oInfo = m_oTravel.m_vStageList[l_iArg];
        const bool l_bLocked = !m_oTravel.m_bStageSelectTest && l_oInfo.m_iIndex > 1 && l_iArg > 0 &&
            std::find(m_oMeta.m_vUnlockedStages.begin(), m_oMeta.m_vUnlockedStages.end(), m_oTravel.m_vStageList[l_iArg - 1].m_strId) == m_oMeta.m_vUnlockedStages.end();
        if (l_bLocked) return;
        m_oBus.f_Publish(sFloorAsked{l_oInfo.m_strId});
        f_CloseStageSelect();
        return;
    }
    if (l_strName == toms::ui::g_pszStageClose) { if (m_oTravel.m_bStageSelectOpen) f_CloseStageSelect(); return; }
}

// A tutorial step's words. "{play}": how this weapon attacks: the tutorial's own fuller words for it ("tutorial.play_" + the
// play; the owner, 2026-11-27: the staff explained), else the battle's short hint.
std::string toms::cGameUi::f_TutorialText(const toms::sTutorialStep& l_oStep) const {
    const toms::cLocale& l_oL = m_oLocale;
    const toms::ePlayType l_ePlayType = m_oBattleSys.f_BattlePlayType();
    // the weapon's own how-to (data/weapon_trial.json), else the play's tutorial words, else its short hint
    const std::string l_strOwn = std::string(toms::key_prefix::g_pszTutorialPlay) + toms::f_PlayTypeName(l_ePlayType);
    const std::string l_strTrial = m_oStory.f_TrialHowTo(m_oGear.f_WeaponKey());
    const std::string l_strHow = !l_strTrial.empty() ? l_strTrial : l_oL.f_Has(l_strOwn) ? l_oL.f_Tr(l_strOwn) : f_PlayHint();
    const bool l_bMenu = m_oBattleSys.f_Commands().f_Choosing() && !l_oStep.m_strMenuText.empty();   // choosing: what to choose
    return f_TrParam(l_oL.f_Tr(l_bMenu ? l_oStep.m_strMenuText : l_oStep.m_strText), toms::field::g_pszPlay, l_strHow);
}

// How the weapon attacks, in a few words: the weapon's own hint ("battle.play_hint_" + the weapon: the long bow), else its
// play's ("battle.play_hint_" + the play), else the point track's.
std::string toms::cGameUi::f_PlayHint() const {
    const toms::ePlayType l_ePlayType = m_oBattleSys.f_BattlePlayType();
    const std::string l_strOwn = std::string(toms::key_prefix::g_pszBattlePlayHint) + m_oGear.f_WeaponKey();
    if (m_oLocale.f_Has(l_strOwn)) return m_oLocale.f_Tr(l_strOwn);
    return m_oLocale.f_Tr(l_ePlayType == toms::ePlayType::eTRACK ? toms::BATTLE_TEXT::g_pszAttackReadyHint
                                                                : std::string(toms::key_prefix::g_pszBattlePlayHint) + toms::f_PlayTypeName(l_ePlayType));
}

int toms::cGameUi::f_MainMenuRowIndex(eMainMenuRow l_eR) const {
    auto l_vOrder = f_MainMenuOrder();
    auto l_itIt = std::find(l_vOrder.begin(), l_vOrder.end(), l_eR);
    return l_itIt == l_vOrder.end() ? 0 : (int)std::distance(l_vOrder.begin(), l_itIt);
}

// ---- short answers (the header has only their lines: it names the types, it does not read them) ----

toms::eMenuTab toms::cGameUi::f_PlayerMenuTab() const { return m_oMenuState.m_eMenuTab; }

int toms::cGameUi::f_ChosenArtStyle() const { return toms::f_ArtStyleIndex(m_oSprites.m_vArtStyles, m_oSettings.m_strArtStyle); }

bool toms::cGameUi::f_FloorMode() const { return !m_oFloors.f_Empty(); }

int toms::cGameUi::f_StoryLineIndex() const { return toms::f_StoryLineIndex(m_oTravel.m_iStoryTurns, (int)m_oTravel.m_vStoryAmbientKeys.size()); }

int toms::cGameUi::f_SettingsStyleRowCount() const { return m_oSprites.m_vArtStyles.size() > 1 ? (int)m_oSprites.m_vArtStyles.size() : 0; }

bool toms::cGameUi::f_ForgeMenuUnlocked() const { return m_oRun.f_Flag("hub.forge"); }

bool toms::cGameUi::f_HubMenuUnlocked() const { return m_oRun.f_Flag("hub.village"); }
