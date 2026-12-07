// dialogue_state.h -- the open dialogue: its file, node, choices and what it is for (cGame::m_oDlg).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8): what was loose in game.h, gathered by what it is for.
#pragma once

#include "object.h"        // cTrackable, TOMS_OBJECT

#include <random>
#include <string>
#include <utility>
#include <vector>
#include <json.hpp>

struct sDialogueNode : public cTrackable {
    std::string m_strText; std::vector<std::pair<std::string,std::string>> m_vChoices;
    TOMS_OBJECT(DialogueNode)
};

// Milestone 4: a parsed dialogue choice, now carrying its optional `action` alongside the
// existing label/next — see Game::enterNode / Game::chooseDialogue / Game::runDialogueAction.
struct sDialogueChoice {
    std::string m_strLabel, m_strNext;
    nlohmann::json m_jAction;   // null if the choice has no action (the common case today)
    // NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md section 6.2): story actions (story_actions.h),
    // whether picking it finishes the dialogue's event, the events it wakes, and its id for `choiceMade`.
    nlohmann::json m_jActions;
    bool m_bFinish = false;
    std::vector<std::string> m_vFire;
    std::string m_strId;
};

namespace toms {

// What the open dialogue is for: a plain dialogue, an NPC's chat line, an event's topic, a finished event's
// after-dialogue, or the topic menu (docs/gameplay/event_editor/08_NPC_DIALOGUE.md, talk_system.h).
enum class eDlgMode { Plain, Chat, Topic, After, Menu };

struct sDialogueState {
    bool m_bInDialogue = false;
    int m_iDlgSel = 0;                     // currently highlighted dialogue choice (gamepad nav)
    std::string m_strDlgNpc;
    std::string m_strDlgNode = "root";
    nlohmann::json m_jDlgData;
    std::vector<sDialogueChoice> m_vDlgChoices;
    eDlgMode m_eDlgMode = eDlgMode::Plain;
    std::string m_strDlgEvent;              // Topic / After: the event
    std::string m_strDlgSpeaker;            // the name on the dialogue box (empty: none)
    std::string m_strDlgTalkNpc;            // the NPC being talked to (the menu's "Just chat")
    bool m_bDlgFinishOnClose = false;     // Topic: the file's "finishOnClose"
    bool m_bDlgReplaced = false;   // a choice's action opened another dialogue (startDialogue): the choice must not close it
    std::mt19937 m_oTalkRng{20261016u};   // "random" chat lines (fixed seed: scripted test runs repeat)
    int m_iVarChangeDepth = 0;            // a variable changed by a varChanged event's own actions: at most 16 deep
};

}  // namespace toms
