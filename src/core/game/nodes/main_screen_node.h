// main_screen_node.h -- the main screen outside the tower as a node of its own (the owner, 2026-12-07;
// docs/project/14_GAME_NODES.md; the screen: docs/gameplay/27 §6).
//
// The hero, the money, the stamina, the tower of the story's chapters and its panels (the stories, a story's chapters,
// the village, the smith), and "challenge it?". The game switches to it (cNodeTree::f_Switch) and away when a climb
// starts. Each call is handed what it shows (sMainFrame: the hero's numbers, the chapters, the village's and smith's
// rows); what the player asked for goes out as an action (sMainAction) the game answers: a climb, the bag, the shop.
// A climb's tally and the no-stamina box are the climb's, not this screen's (they show over the floor too).
#pragma once

#include "game_node.h"
#include "climb_start.h" // toms::sClimbChoice
#include "tower_run.h"   // toms::sTowerRunRules, sTowerStory, sTowerChapter
#include "ui_state.h"    // toms::sUiMain, sUiTowerRow

#include <functional>
#include <string>
#include <vector>

namespace toms {

enum class eMainPanel { None = 0, Stories = 1, Chapters = 2, Village = 3, Smith = 4 };   // sUiMain::m_iPanel

enum class eMainAction {
    StartClimb,   // m_strId: the chapter (the player said yes); m_iIndex 1: from the highest floor reached
    OpenBag,      // the player menu's Items tab
    OpenQuests,   // ...its Events tab
    OpenShop,
    Village,      // m_iIndex: a row of sMainFrame::m_vVillageRows
    Upgrade,      // m_iIndex: a row of sMainFrame::m_vSmithRows
    Notice,       // m_pszKey: a line of text (toms::<GROUP>_TEXT), shown m_iMs
    Sound,        // m_pszKey: a sound (toms::key)
    Ruin,         // m_strId: the event of a place whose house is a ruin: say so (docs/gameplay/53)
};

struct sMainAction {
    eMainAction m_eKind = eMainAction::Sound;
    std::string m_strId;
    int m_iIndex = -1;
    const char* m_pszKey = nullptr;
    int m_iMs = 0;
};

// What the screen shows and asks about, handed in with each call.
struct sMainFrame {
    const sTowerRunRules* m_pRules = nullptr;
    std::function<std::string(const char*)> m_fnTr;                                 // a line of text by its key
    std::function<std::vector<std::string>(const std::string&)> m_fnFloors;         // a chapter's floors (by its floorsOf)
    std::function<bool(const std::string&)> m_fnCleared;                            // a chapter cleared (by its id)
    std::function<bool(const sTowerChapter&)> m_fnOpen;                             // a chapter open (its floors there, the one before cleared)
    std::function<std::string(const sTowerChapter&)> m_fnChapterName;
    std::function<sClimbChoice(const sTowerChapter&)> m_fnStart;                    // where a climb of it may start (climb_start.h)
    std::function<bool(const std::string&)> m_fnRuin;   // the place this event opens is a ruin: closed (null: none is)
    bool m_bSmithOn = false;   // the blacksmith rescued: his panel
    bool m_bShopOn = false;    // the store unlocked
    int m_iDungeonBest = 0;    // the deepest floor reached in the dungeon tower (0: none)
    int m_iMaxLv = 99;         // the level table's last
    int m_iLv = 1, m_iHp = 0, m_iMaxHp = 1, m_iAtk = 0, m_iDef = 0, m_iGold = 0, m_iCrystals = 0;
    int m_iStamina = 0, m_iStaminaMax = 0, m_iStaminaNextSec = 0;   // 0: full
    std::vector<sUiTowerRow> m_vVillageRows, m_vSmithRows;          // the village's places, the smith's weapons
};

class cMainScreenNode : public cGameNode {
public:
    cMainScreenNode();

    void f_SetOnAction(std::function<void(const sMainAction&)> l_fnFn) { m_fnOnAction = std::move(l_fnFn); }

    eMainPanel f_Panel() const { return m_ePanel; }
    void f_ShowPanel(eMainPanel l_ePanel) { m_ePanel = l_ePanel; }
    void f_Reset() { m_ePanel = eMainPanel::None; m_strConfirm.clear(); }   // no panel, nothing asked
    const std::string& f_Confirm() const { return m_strConfirm; }    // a chapter waiting for "challenge it?"
    const sTowerStory* f_Story(const sTowerRunRules& l_oRules) const;   // the story shown (the first by default)

    // A button of main.rml; false: not one of this screen's
    bool f_Event(const std::string& l_strName, int l_iArg, const sMainFrame& l_oF);
    void f_BuildUi(const sMainFrame& l_oF, sUiMain& l_oM) const;

protected:
    void f_OnEnter() override;
    void f_OnLeave() override;

private:
    void f_Act(eMainAction l_eKind, const char* l_pszKey = nullptr, int l_iIndex = -1, const std::string& l_strId = std::string(), int l_iMs = 0);
    void f_Ask(const std::string& l_strChapter, const sMainFrame& l_oF);
    sUiTowerRow f_ChapterRow(const sTowerChapter& l_oC, int l_iN, const sMainFrame& l_oF) const;

    std::function<void(const sMainAction&)> m_fnOnAction;
    eMainPanel m_ePanel = eMainPanel::None;
    std::string m_strStory;     // the story shown ("": the first)
    std::string m_strConfirm;   // a chapter picked, waiting for "challenge it?" (docs/gameplay/30 §4)
};

}  // namespace toms
