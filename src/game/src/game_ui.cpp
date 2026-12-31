// game_ui.cpp -- see game_ui.h.
#include "perf.h"   // toms::perf: the performance checker (F4)
#include "cinema_names.h"
#include "work_names.h"
#include "ui_names.h"     // toms::ui: the names the .rml / .rcss files use
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_ui.h"
#include "game_ui/ui_model.h"

#include "game.h"
#include "res_keys.h"   // toms::key: the .rml documents
#include "rml_ui.h"

#include <RmlUi/Core.h>

#include <cstring>
#include <filesystem>

namespace toms::next {

namespace {

// Which document shows when, by its key in assets/media/resources.json (res_keys.h). Order = load order; the stacking
// itself is each document's `z-index` in its .rcss (the overlay document is always on top).
struct sDocSpec { const char* m_pszKey; bool (*m_fnVisible)(const toms::sUiState&); };
const sDocSpec g_arrDocs[] = {
    {toms::key::g_pszUiHud,          [](const toms::sUiState& l_oS) { return l_oS.m_oHud.m_bVisible; }},
    {toms::key::g_pszUiBattle,       [](const toms::sUiState& l_oS) { return l_oS.m_oBattle.m_bVisible; }},
    {toms::key::g_pszUiDialogue,     [](const toms::sUiState& l_oS) { return l_oS.m_oDialogue.m_bVisible; }},
    {toms::key::g_pszUiStore,        [](const toms::sUiState& l_oS) { return l_oS.m_oStore.m_bVisible; }},
    {toms::key::g_pszUiStageSelect,  [](const toms::sUiState& l_oS) { return l_oS.m_oStageSelect.m_bVisible; }},
    {toms::key::g_pszUiMain,         [](const toms::sUiState& l_oS) { return l_oS.m_oMain.m_bVisible; }},
    {toms::key::g_pszUiPlayer,       [](const toms::sUiState& l_oS) { return l_oS.m_oPlayer.m_bVisible; }},
    {toms::key::g_pszUiSaveload,     [](const toms::sUiState& l_oS) { return l_oS.m_oSaveload.m_bVisible; }},
    {toms::key::g_pszUiDialogs,      [](const toms::sUiState& l_oS) { return l_oS.m_oStairs.m_bVisible || l_oS.m_oStore.m_bUnlockedDialog || l_oS.m_oNotice.m_bVisible; }},
    {toms::key::g_pszUiTitle,        [](const toms::sUiState& l_oS) { return l_oS.m_oTitle.m_bVisible; }},
    {toms::key::g_pszUiEnding,       [](const toms::sUiState& l_oS) { return l_oS.m_oEnding.m_bVisible; }},
    {toms::key::g_pszUiMinigame,     [](const toms::sUiState& l_oS) { return l_oS.m_oMinigame.m_bVisible; }},
    {toms::key::g_pszUiControls,     [](const toms::sUiState& l_oS) { return l_oS.m_oControls.m_bVisible; }},
    {toms::key::g_pszUiCinema,       [](const toms::sUiState& l_oS) { return l_oS.m_oCinema.m_bVisible; }},
    {toms::key::g_pszUiWork,         [](const toms::sUiState& l_oS) { return l_oS.m_oWork.m_bVisible; }},
    {toms::key::g_pszUiOverlay,      [](const toms::sUiState&)   { return true; }},
};

// Every UiState type, in the order they hold each other.
void f_RegisterTypes(Rml::DataModelConstructor& l_oC) {
    f_RegisterCommonTypes(l_oC);
    f_RegisterBattleTypes(l_oC);
    f_RegisterMenuTypes(l_oC);
    f_RegisterScreenTypes(l_oC);
}

}  // namespace

bool cGameUi::f_Init(Rml::Context* l_pCtx, cGame* l_pGame, const std::string& l_strUiDir, std::string& l_strError) {
    m_pCtx = l_pCtx;
    m_pGame = l_pGame;
    // generic_string: RmlUi joins relative URLs (images, stylesheets) on '/' only.
    m_strDir = std::filesystem::path(l_strUiDir).generic_string();

    Rml::DataModelConstructor l_oC = m_pCtx->CreateDataModel(toms::ui::g_pszGame);
    if (!l_oC) { l_strError = "RmlUi: could not create the \"game\" data model"; return false; }
    m_bModel = true;
    f_RegisterTypes(l_oC);
    l_oC.Bind(toms::ui::g_pszTitle, &m_oState.m_oTitle);
    l_oC.Bind(toms::ui::g_pszHud, &m_oState.m_oHud);
    l_oC.Bind(toms::ui::g_pszBattle, &m_oState.m_oBattle);
    l_oC.Bind(toms::ui::g_pszDialogue, &m_oState.m_oDialogue);
    l_oC.Bind(toms::ui::g_pszPlayer, &m_oState.m_oPlayer);
    l_oC.Bind(toms::ui::g_pszSaveload, &m_oState.m_oSaveload);
    l_oC.Bind(toms::ui::g_pszStore, &m_oState.m_oStore);
    l_oC.Bind(toms::ui::g_pszMenu, &m_oState.m_oMenu);
    l_oC.Bind(toms::ui::g_pszStairs, &m_oState.m_oStairs);
    l_oC.Bind(toms::ui::g_pszNotice, &m_oState.m_oNotice);
    l_oC.Bind(toms::ui::g_pszStageSelect, &m_oState.m_oStageSelect);
    l_oC.Bind(toms::ui::g_pszMain, &m_oState.m_oMain);
    l_oC.Bind(toms::ui::g_pszEnding, &m_oState.m_oEnding);
    l_oC.Bind(toms::ui::g_pszMinigame, &m_oState.m_oMinigame);
    l_oC.Bind(toms::ui::g_pszControls, &m_oState.m_oControls);
    l_oC.Bind(toms::ui::g_pszCinema, &m_oState.m_oCinema);
    l_oC.Bind(toms::ui::g_pszWork, &m_oState.m_oWork);
    l_oC.Bind(toms::ui::g_pszOverlay, &m_oState.m_oOverlay);
    // act('name') / act('name', n): the one event every button uses. The innermost handler wins
    // (a choice inside the dialogue box must not also count as a click on the box).
    l_oC.BindEventCallback(toms::ui::g_pszAct, [this](Rml::DataModelHandle, Rml::Event& l_oEv, const Rml::VariantList& l_vArgs) {
        l_oEv.StopPropagation();
        if (l_vArgs.empty()) return;
        m_pGame->f_UiEvent(l_vArgs[0].Get<Rml::String>(), l_vArgs.size() > 1 ? l_vArgs[1].Get<int>(0) : 0);
    });

    m_pGame->f_BuildUiState(m_oState);   // the documents bind to a filled model
    f_PublishSprites();
    if (!f_LoadDocuments(l_strError)) return false;
    f_Sync();                        // show the right documents before the first frame is drawn
    return true;
}

bool cGameUi::f_LoadDocuments(std::string& l_strError) {
    m_vDocs.clear();
    for (const sDocSpec& l_oSpec : g_arrDocs) {
        sDoc l_oD;
        l_oD.m_strFile = m_pGame->f_PathOf(l_oSpec.m_pszKey);
        l_oD.m_pDoc = m_pCtx->LoadDocument(l_oD.m_strFile);
        if (!l_oD.m_pDoc) { l_strError = "RmlUi could not load " + l_oD.m_strFile + " (see the console log)"; return false; }
        if (m_strFamily != "toms") l_oD.m_pDoc->SetProperty("font-family", m_strFamily);
        // a phone (Android, a phone's browser, --phone): the .rcss "body.phone" rules make what is read and tapped bigger
        // (the design canvas is 768 on its short side everywhere: only a few centimetres on a phone)
        l_oD.m_pDoc->SetClass(toms::ui::g_pszPhone, m_pGame->f_IsPhone());
        m_vDocs.push_back(l_oD);
    }
    return true;
}

// Every document that shows sprites links "_atlas.rcss": the RmlUi @spritesheet for the atlas the
// game loaded (Game::uiSpritesheet). It is made in memory from that atlas, so the UI and the map
// always agree, and a .rml file only names sprites (<img data-attr-sprite="..."/>).
void cGameUi::f_PublishSprites() {
    m_iSpriteRevision = m_pGame->f_SpriteAtlasRevision();
    const std::string l_strSheet = m_pGame->f_UiSpritesheet();
    if (l_strSheet.empty()) Rml::Log::Message(Rml::Log::LT_ERROR, "no prebuilt sprite atlas: the UI has no icons (assets/media/atlas)");
    for (const std::string& l_strName : m_pGame->f_MissingUiSprites())
        Rml::Log::Message(Rml::Log::LT_ERROR, "sprite '%s' is used by the game data but is not in the atlas", l_strName.c_str());
    cRmlUi::f_SetVirtualFile("_atlas.rcss", l_strSheet);
}

void cGameUi::f_SetFontFamily(const std::string& l_strFamily) {
    if (l_strFamily == m_strFamily) return;
    m_strFamily = l_strFamily;
    for (sDoc& l_oD : m_vDocs)
        if (l_oD.m_pDoc) l_oD.m_pDoc->SetProperty("font-family", m_strFamily);
}

void cGameUi::f_Shutdown() {
    for (sDoc& l_oD : m_vDocs) if (l_oD.m_pDoc) l_oD.m_pDoc->Close();
    m_vDocs.clear();
    if (m_pCtx && m_bModel) m_pCtx->RemoveDataModel(toms::ui::g_pszGame);
    m_bModel = false;
    m_pCtx = nullptr;
}

void cGameUi::f_Reload() {
    if (!m_pCtx) return;
    m_bDirtiedOnce = false;   // the documents come back fresh: every screen once more (f_Sync)
    for (sDoc& l_oD : m_vDocs) if (l_oD.m_pDoc) l_oD.m_pDoc->Close();
    Rml::Factory::ClearStyleSheetCache();
    Rml::Factory::ClearTemplateCache();
    std::string l_strError;
    if (!f_LoadDocuments(l_strError)) Rml::Log::Message(Rml::Log::LT_ERROR, "%s", l_strError.c_str());
}

std::string cGameUi::f_ReloadIfChanged() {
    namespace fs = std::filesystem;
    std::error_code l_oEc;
    std::string l_strChanged;
    std::map<std::string, fs::file_time_type> l_mapNow;
    for (const fs::directory_entry& l_oE : fs::directory_iterator(fs::u8path(m_strDir), l_oEc)) {
        const std::string l_strExt = l_oE.path().extension().string();
        if (l_strExt != ".rml" && l_strExt != ".rcss") continue;
        const fs::file_time_type l_oT = l_oE.last_write_time(l_oEc);
        if (l_oEc) continue;
        const std::string l_strName = l_oE.path().filename().u8string();
        l_mapNow[l_strName] = l_oT;
        if (m_bStamped && (!m_mapStamps.count(l_strName) || m_mapStamps[l_strName] != l_oT)) l_strChanged = l_strName;
    }
    if (m_bStamped && l_strChanged.empty() && l_mapNow.size() != m_mapStamps.size()) l_strChanged = "(a file removed)";
    m_mapStamps = std::move(l_mapNow);
    m_bStamped = true;
    if (!l_strChanged.empty()) f_Reload();
    return l_strChanged;
}

void cGameUi::f_Sync() {
    if (!m_pCtx || !m_pGame) return;
    if (m_pGame->f_SpriteAtlasRevision() != m_iSpriteRevision) {   // another atlas loaded: new sheet, reload
        f_PublishSprites();
        f_Reload();
    }
    // A screen that is closing keeps its last values while it hides: its rows would otherwise
    // vanish under elements that are still bound to them (and flash empty for a frame).
    toms::sUiState l_oNext;
    { toms::perf::cScope l_oP(toms::perf::section::g_pszUpdateUiBuild); m_pGame->f_BuildUiState(l_oNext); }
    toms::perf::cScope l_oPerfSync(toms::perf::section::g_pszUpdateUiSync);
    auto l_fnTake = [](auto& l_oCur, auto& l_oNxt) { if (l_oNxt.m_bVisible) l_oCur = std::move(l_oNxt); else l_oCur.m_bVisible = false; };
    l_fnTake(m_oState.m_oTitle, l_oNext.m_oTitle);
    m_oState.m_oTitle.m_bScene = m_bTitleScene;
    l_fnTake(m_oState.m_oHud, l_oNext.m_oHud);
    l_fnTake(m_oState.m_oBattle, l_oNext.m_oBattle);
    // Where the battle screen drew the attack track's points (last frame's layout), for the track's hint particles,
    // which the game draws over the UI (Game::comboHint).
    for (size_t l_nI = 0; l_nI < m_vDocs.size() && l_nI < std::size(g_arrDocs); l_nI++) {
        if (std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiBattle) != 0 || !m_vDocs[l_nI].m_pDoc || !m_vDocs[l_nI].m_bShown) continue;
        Rml::ElementList l_vPts;
        m_vDocs[l_nI].m_pDoc->QuerySelectorAll(l_vPts, ".track .pt");
        std::vector<glm::vec2> l_vAt;
        for (Rml::Element* l_pE : l_vPts) {
            const Rml::Vector2f l_oO = l_pE->GetAbsoluteOffset(Rml::BoxArea::Border), l_oSz = l_pE->GetBox().GetSize(Rml::BoxArea::Border);
            l_vAt.push_back({l_oO.x + l_oSz.x * 0.5f, l_oO.y + l_oSz.y * 0.5f});
        }
        m_pGame->f_SetComboPointsOnScreen(std::move(l_vAt));
        auto l_fnBox = [](Rml::Element* l_pE) {   // the fighters' boxes (battle.rcss #player / .foe .fbox)
            if (!l_pE) return glm::vec4(0.0f);
            const Rml::Vector2f l_oO = l_pE->GetAbsoluteOffset(Rml::BoxArea::Border), l_oSz = l_pE->GetBox().GetSize(Rml::BoxArea::Border);
            return glm::vec4(l_oO.x, l_oO.y, l_oSz.x, l_oSz.y);
        };
        Rml::ElementList l_vFb;
        m_vDocs[l_nI].m_pDoc->QuerySelectorAll(l_vFb, ".foe .fbox");
        std::vector<glm::vec4> l_vFoes;
        for (Rml::Element* l_pE : l_vFb) l_vFoes.push_back(l_fnBox(l_pE));
        const glm::vec4 l_v4Pb = l_fnBox(m_vDocs[l_nI].m_pDoc->GetElementById(toms::ui::g_pszPlayer));
        if (l_v4Pb.z > 0 && !l_vFoes.empty() && l_vFoes[0].z > 0) m_pGame->f_SetBattleBoxes(l_v4Pb, l_vFoes);
    }
    l_fnTake(m_oState.m_oDialogue, l_oNext.m_oDialogue);
    l_fnTake(m_oState.m_oPlayer, l_oNext.m_oPlayer);
    l_fnTake(m_oState.m_oSaveload, l_oNext.m_oSaveload);
    l_fnTake(m_oState.m_oMenu, l_oNext.m_oMenu);
    l_fnTake(m_oState.m_oStairs, l_oNext.m_oStairs);
    l_fnTake(m_oState.m_oNotice, l_oNext.m_oNotice);
    l_fnTake(m_oState.m_oStageSelect, l_oNext.m_oStageSelect);
    l_fnTake(m_oState.m_oMain, l_oNext.m_oMain);
    l_fnTake(m_oState.m_oEnding, l_oNext.m_oEnding);
    l_fnTake(m_oState.m_oMinigame, l_oNext.m_oMinigame);   // a reward event (docs/gameplay/07 phase 6)
    l_fnTake(m_oState.m_oControls, l_oNext.m_oControls);   // Settings > Controls (docs/gameplay/46)
    l_fnTake(m_oState.m_oCinema, l_oNext.m_oCinema);       // a story cinematic (docs/gameplay/48)
    l_fnTake(m_oState.m_oWork, l_oNext.m_oWork);           // the town's board and jobs (docs/gameplay/50)
    if (l_oNext.m_oStore.m_bVisible || l_oNext.m_oStore.m_bUnlockedDialog) m_oState.m_oStore = std::move(l_oNext.m_oStore);
    else { m_oState.m_oStore.m_bVisible = false; m_oState.m_oStore.m_bUnlockedDialog = false; }
    m_oState.m_oOverlay = std::move(l_oNext.m_oOverlay);
    // The screens on show are re-evaluated each frame (RmlUi only touches elements whose value changed, and data-for
    // keeps its existing elements, so this never restarts a transition). A hidden screen is left alone: re-checking
    // every binding of every document each frame (DirtyAllVariables) was most of the UI's time (docs/engine/25 §4).
    // A screen is dirtied once more the frame it closes, so it hides.
    if (Rml::DataModelHandle l_oH = m_pCtx->GetDataModel(toms::ui::g_pszGame).GetModelHandle()) {
        const struct { const char* m_pszName; bool m_bShown; } l_arrScreens[] = {
            {toms::ui::g_pszTitle, m_oState.m_oTitle.m_bVisible},       {toms::ui::g_pszHud, m_oState.m_oHud.m_bVisible},
            {toms::ui::g_pszBattle, m_oState.m_oBattle.m_bVisible},     {toms::ui::g_pszDialogue, m_oState.m_oDialogue.m_bVisible},
            {toms::ui::g_pszPlayer, m_oState.m_oPlayer.m_bVisible},     {toms::ui::g_pszSaveload, m_oState.m_oSaveload.m_bVisible},
            {toms::ui::g_pszStore, m_oState.m_oStore.m_bVisible || m_oState.m_oStore.m_bUnlockedDialog},
            {toms::ui::g_pszMenu, m_oState.m_oMenu.m_bVisible},         {toms::ui::g_pszStairs, m_oState.m_oStairs.m_bVisible},
            {toms::ui::g_pszNotice, m_oState.m_oNotice.m_bVisible},     {toms::ui::g_pszStageSelect, m_oState.m_oStageSelect.m_bVisible},
            {toms::ui::g_pszMain, m_oState.m_oMain.m_bVisible},
            {toms::ui::g_pszEnding, m_oState.m_oEnding.m_bVisible},     {toms::ui::g_pszMinigame, m_oState.m_oMinigame.m_bVisible},
            {toms::ui::g_pszControls, m_oState.m_oControls.m_bVisible}, {toms::ui::g_pszCinema, m_oState.m_oCinema.m_bVisible},
            {toms::ui::g_pszWork, m_oState.m_oWork.m_bVisible},
        };
        static_assert(std::size(l_arrScreens) <= m_nScreens, "GameUi::m_arrWasShown: one per screen");
        for (size_t l_nI = 0; l_nI < std::size(l_arrScreens); l_nI++) {
            if (l_arrScreens[l_nI].m_bShown || m_arrWasShown[l_nI] || !m_bDirtiedOnce) l_oH.DirtyVariable(l_arrScreens[l_nI].m_pszName);
            m_arrWasShown[l_nI] = l_arrScreens[l_nI].m_bShown;
        }
        l_oH.DirtyVariable(toms::ui::g_pszOverlay);   // the toasts and notices: over every screen
        m_bDirtiedOnce = true;
    }
    // Settings > Graphics > Text size makes the rows taller: the selected one is scrolled to again.
    std::string l_strTextScale;
    for (const sDoc& l_oD : m_vDocs)
        if (l_oD.m_pDoc && l_oD.m_pDoc->GetContext()) { l_strTextScale = "|" + std::to_string(l_oD.m_pDoc->GetContext()->GetDensityIndependentPixelRatio()); break; }
    {   // which entry the player menu has selected: a change (keyboard or click) scrolls it into view
        std::string l_strKey = std::to_string(m_oState.m_oPlayer.m_iTab) + "|";
        auto l_fnAt = [&](const auto& l_oV) { for (size_t l_nI = 0; l_nI < l_oV.size(); l_nI++) if (l_oV[l_nI].m_bSelected) return (int)l_nI; return -1; };
        l_strKey += std::to_string(l_fnAt(m_oState.m_oPlayer.m_vCells)) + "|" + std::to_string(l_fnAt(m_oState.m_oPlayer.m_vEvRows)) + "|" +
               std::to_string(l_fnAt(m_oState.m_oPlayer.m_vAttrs)) + "|" + std::to_string(l_fnAt(m_oState.m_oMenu.m_vRows)) + l_strTextScale;
        if (l_strKey != m_strPlayerSelKey) { m_strPlayerSelKey = l_strKey; m_iScrollFrames = 2; }
    }
    {   // the title's selected row: its Settings list scrolls (Graphics made it longer than the screen, docs/engine/27)
        int l_iSel = -1;
        for (size_t l_nI = 0; l_nI < m_oState.m_oTitle.m_vRows.size(); l_nI++) if (m_oState.m_oTitle.m_vRows[l_nI].m_bSelected) l_iSel = (int)l_nI;
        const std::string l_strKey = std::to_string(m_oState.m_oTitle.m_iPage) + "|" + std::to_string(l_iSel) + l_strTextScale;
        if (l_strKey != m_strTitleSelKey) { m_strTitleSelKey = l_strKey; m_iTitleScrollFrames = 2; }
    }
    {   // Settings > Controls: its marked cell
        int l_iSel = -1;
        const auto& l_vR = m_oState.m_oControls.m_vRows;
        for (size_t l_nI = 0; l_nI < l_vR.size(); l_nI++) if (l_vR[l_nI].m_bSelected || l_vR[l_nI].m_bKeysSelected || l_vR[l_nI].m_bPadSelected) l_iSel = (int)l_nI;
        const std::string l_strKey = std::to_string(m_oState.m_oControls.m_bVisible) + "|" + std::to_string(l_iSel) + l_strTextScale;
        if (l_strKey != m_strControlsSelKey) { m_strControlsSelKey = l_strKey; m_iControlsScrollFrames = 2; }
    }
    {   // the town's board: its marked row
        int l_iSel = -1;
        const auto& l_vR = m_oState.m_oWork.m_vRows;
        for (size_t l_nI = 0; l_nI < l_vR.size(); l_nI++) if (l_vR[l_nI].m_bSelected) l_iSel = (int)l_nI;
        const std::string l_strKey = std::to_string(m_oState.m_oWork.m_bVisible ? m_oState.m_oWork.m_iPage : 0) + "|" + std::to_string(l_iSel) + l_strTextScale;
        if (l_strKey != m_strWorkSelKey) { m_strWorkSelKey = l_strKey; m_iWorkScrollFrames = 2; }
    }
    for (size_t l_nI = 0; l_nI < m_vDocs.size(); l_nI++) {
        sDoc& l_oD = m_vDocs[l_nI];
        if (!l_oD.m_pDoc) continue;
        const bool l_bWant = g_arrDocs[l_nI].m_fnVisible(m_oState);
        // The player menu's grids and lists scroll: an entry selected with the keyboard is scrolled
        // into view. The selection is laid out by the next context update, so this looks one frame later.
        if (l_bWant && l_oD.m_bShown && m_iScrollFrames > 0 && std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiPlayer) == 0) {
            --m_iScrollFrames;
            for (Rml::Element* l_pSel : {l_oD.m_pDoc->QuerySelector(toms::ui::g_pszCellSelected), l_oD.m_pDoc->QuerySelector(toms::ui::g_pszEvrowSelected),
                                      l_oD.m_pDoc->QuerySelector(toms::ui::g_pszAttrSelected), l_oD.m_pDoc->QuerySelector(toms::ui::g_pszSysPageRowSelected)})
                if (l_pSel) l_pSel->ScrollIntoView(Rml::ScrollIntoViewOptions(Rml::ScrollAlignment::Nearest, Rml::ScrollAlignment::Nearest,
                                                                       Rml::ScrollBehavior::Instant, Rml::ScrollParentage::Closest));
        }
        if (l_bWant && l_oD.m_bShown && std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiPlayer) == 0) f_ScrollWeaponInfo(l_oD.m_pDoc);
        if (l_bWant && l_oD.m_bShown && m_iTitleScrollFrames > 0 && std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiTitle) == 0) {
            --m_iTitleScrollFrames;
            if (Rml::Element* l_pSel = l_oD.m_pDoc->QuerySelector(toms::ui::g_pszTitleRowSelected))
                l_pSel->ScrollIntoView(Rml::ScrollIntoViewOptions(Rml::ScrollAlignment::Nearest, Rml::ScrollAlignment::Nearest,
                                                                  Rml::ScrollBehavior::Instant, Rml::ScrollParentage::Closest));
        }
        if (l_bWant && l_oD.m_bShown && m_iControlsScrollFrames > 0 && std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiControls) == 0) {
            --m_iControlsScrollFrames;
            if (Rml::Element* l_pSel = l_oD.m_pDoc->QuerySelector(toms::ui::g_pszCtlSelected))
                l_pSel->ScrollIntoView(Rml::ScrollIntoViewOptions(Rml::ScrollAlignment::Nearest, Rml::ScrollAlignment::Nearest,
                                                                  Rml::ScrollBehavior::Instant, Rml::ScrollParentage::Closest));
        }
        if (l_bWant && l_oD.m_bShown && m_iWorkScrollFrames > 0 && std::strcmp(g_arrDocs[l_nI].m_pszKey, toms::key::g_pszUiWork) == 0) {
            --m_iWorkScrollFrames;
            if (Rml::Element* l_pSel = l_oD.m_pDoc->QuerySelector(toms::ui::g_pszWorkRowSelected))
                l_pSel->ScrollIntoView(Rml::ScrollIntoViewOptions(Rml::ScrollAlignment::Nearest, Rml::ScrollAlignment::Nearest,
                                                                  Rml::ScrollBehavior::Instant, Rml::ScrollParentage::Closest));
        }
        if (l_bWant == l_oD.m_bShown) continue;
        if (l_bWant) l_oD.m_pDoc->Show(Rml::ModalFlag::None, Rml::FocusFlag::None);
        else l_oD.m_pDoc->Hide();
        l_oD.m_bShown = l_bWant;
    }
}

// A weapon's details (docs/gameplay/30 §1c): from the top when they open, then a step for each up / down pressed
void cGameUi::f_ScrollWeaponInfo(Rml::ElementDocument* l_pDoc) {
    const toms::sUiWeaponInfo& l_oInfo = m_oState.m_oPlayer.m_oInfo;
    if (!l_oInfo.m_bVisible) { m_iInfoResetFrames = 2; m_iInfoScroll = 0; return; }
    Rml::Element* l_pBox = l_pDoc->GetElementById(toms::ui::g_pszWeaponScroll);
    if (!l_pBox) return;
    if (m_iInfoResetFrames > 0) { --m_iInfoResetFrames; l_pBox->SetScrollTop(0.0f); return; }
    if (l_oInfo.m_iScroll == m_iInfoScroll) return;
    l_pBox->SetScrollTop(l_pBox->GetScrollTop() + (float)(l_oInfo.m_iScroll - m_iInfoScroll) * l_pBox->GetClientHeight() * 0.25f);
    m_iInfoScroll = l_oInfo.m_iScroll;
}

}  // namespace toms::next
