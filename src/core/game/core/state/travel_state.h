// travel_state.h -- moving between floors: the floor's story lines and act card, Stage Select, the stairs' confirm,
// the notices, the stairs' places, the next floor asked for ahead (cGame::m_oTravel).
// One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace toms {

// Milestone 8: one entry of Stage Select. `preview` is the recommended-stats blurb, authored per stage JSON's optional
// top-level "preview" string (empty for a file that doesn't set one).
struct sStageInfo { std::string m_strId; std::string m_strName; int m_iIndex = 0; std::string m_strPreview;
                    std::string m_strFileStem; };   // filename stem, e.g. "stage01" (the id inside the JSON is
                                                    // "stage_01" -- the game loads by stem, so matching needs both)

// Q7: an OK popup ("Stairs unlocked: the stairs on floor 3 ..."), queued
struct sNotice {
    std::string m_strTitle, m_strBody;
    std::string m_strYes, m_strOk;   // a question: its yes button (cGame::f_ConfirmNotice), and the other's own words; empty: OK alone
    std::function<void()> m_fnYes, m_fnNo;   // ...what each does (none: the yes is the memory's, the other only closes it)
};

struct sTravelState {
    // S3.5 (c): what the footer says while the run is on a floor -- the floor's own intro line, which
    // then rotates through its ambient lines as the player moves (storyLineIndex, floor_table.h).
    std::string m_strStoryIntroKey;
    std::vector<std::string> m_vStoryAmbientKeys;
    int m_iStoryTurns = 0;
    // S3.5 (c): the act card shown for a couple of seconds when a floor with indexInAct == 1 loads.
    float m_fChapterCardMs = 0.0f;
    std::string m_strChapterCardTitle;
    std::string m_strCurFloorId;              // "F07" while the run is on a generated/boss floor, else ""
    // Milestone 5: Stage Select hub state.
    bool m_bCutting = false;            // the hero is cutting down a far weaker monster on the map: nothing else moves (quick_kill.h)
    bool m_bStageSelectOpen = false;
    bool m_bStageSelectTest = false;   // opened from Settings > Test: every floor can be picked
    std::vector<sStageInfo> m_vStageList;
    bool m_bStageListLoaded = false;
    // Milestone 9: stairs confirm-before-transition state (requestStageTransition)
    bool m_bStairsConfirmOpen = false;
    bool m_bStairsConfirmIsUp = false;
    std::string m_strStairsConfirmTarget;
    std::string m_strStairsConfirmGoEvent;       // the "go to the stairs" event taking the asked stair finishes
    std::vector<sNotice> m_vNotices;
    std::map<std::string, std::pair<int, int>> m_mapStairSpots;   // "F01>F02" -> the stair's tile, from floors loaded so far
    std::string m_strPrefetchedFor;                      // the floor whose next floor was asked for ahead (Q153)
};

}  // namespace toms
