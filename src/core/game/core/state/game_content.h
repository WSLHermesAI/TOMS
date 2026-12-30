// game_content.h -- the game's content tables, read once at load and never changed by play: monsters, gear, skills,
// forge, village, actives, endings, rebirth, missions, behaviours, footprints, NPCs, events, stairs' locks, the tower's
// rules and chapters, and the small setting files (cGame::m_oData). What the player owns or has done lives elsewhere
// (the run, the meta save, the gear). One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include "game_names.h"         // toms::event_trigger
#include "equipment_system.h"   // toms::sEquipmentDefinition
#include "skill_system.h"       // toms::sSkillDefinition
#include "forge_system.h"       // toms::sForgeRecipeDefinition
#include "hub_system.h"         // toms::sHubLocationDefinition
#include "equipment_actives.h"  // toms::sActiveDefinition
#include "ending_system.h"      // toms::sEndingsTable
#include "cycle_system.h"       // toms::sCyclesConfig
#include "mission_system.h"     // toms::sMissionDefinition
#include "run_away.h"           // toms::sRunAwayParams
#include "footprint.h"          // toms::sFootprintSpec
#include "talk_system.h"        // toms::talk::sNpcDef, sTopic
#include "event_files.h"        // toms::sEventPickup
#include "weapon_upgrade.h"     // toms::sWeaponUpgradeRules
#include "tower_run.h"          // toms::sTowerRunRules

#include <map>
#include <string>
#include <vector>
#include <json.hpp>

namespace toms {

// The events (data/events/<folder>/<id>.json; event_files.h), for the player's event log (docs/gameplay/event_editor/06_EVENT_LOGIC.md
// section 7): titles, descriptions, links, and whether the event is listed (its kind's "inLog" in
// events/kinds.json, or its own). Floor events with no file still fire; they are just not listed.
struct sEventDef {
    std::string m_strKind, m_strTitleKey, m_strDescKey;
    std::string m_strStairsFrom, m_strStairsTo;     // a "go to the stairs" event (Q7): its text is built from these
    std::vector<std::string> m_vNext;
    nlohmann::json m_jRequires;              // null = none
    nlohmann::json m_jActions;               // null = none: story actions (story_actions.h), run once
    std::string m_strTrigger = event_trigger::g_pszStep;         // "step" / "talk" / "chain" / "varChanged" (06 section 1)
    std::string m_strTriggerVar;               // "varChanged": the variable
    std::string m_strTriggerFloor;             // "floorEntered": the floor
    bool m_bOnce = true;                     // false: repeatable, until maxTimes (0 = no limit); next wakes once
    int m_iMaxTimes = 0;
    std::string m_strTextKey;                  // "text"
    sEventPickup m_oPickup;                    // what stepping on its tile gives or costs, each time
    bool m_bInLog = true;
    std::string m_strFolder;                   // its folder of data/events ("ch03", "later1"): whose story it is
};

// Q7: a stair an event opens (event id -> these, m_mapStairUnlocks)
struct sStairUnlock { std::string m_strFloor, m_strTo; };

struct sGameContent {
    std::map<std::string, nlohmann::json> m_mapEnemyTpl;   // data/enemies.json: the monsters' records
    // The gear's definitions (data/items.json's weapons / armor / talents); what is worn: cGame::m_oGear
    std::map<std::string, sEquipmentDefinition> m_mapEquipmentDefs;
    // S4: the skill tree (data/skills.json); what is OWNED lives on the run (cRunStoryState)
    std::map<std::string, sSkillDefinition> m_mapSkillDefs;
    // S5: forging (data/forge.json); what is KNOWN lives on the meta save (MetaSaveData::forgeRecipesKnown)
    std::map<std::string, sForgeRecipeDefinition> m_mapForgeDefs;
    // S6: the village hub (data/hub.json); unlocking is reading the run flag its unlockFlag names
    std::map<std::string, sHubLocationDefinition> m_mapHubDefs;
    // S7: equipment actives
    std::map<std::string, sActiveDefinition> m_mapActiveDefs;
    sEndingsTable m_oEndingsTable;    // M7: the endings
    sCyclesConfig m_oCyclesConfig;    // M8: the rebirth config
    // Milestone 4 / 8: data/missions.json (the trackers, live state, are cGame's)
    std::map<std::string, sMissionDefinition> m_mapMissionDefs;
    // data/monster_behaviors.json by name (docs/gameplay/31)
    std::map<std::string, sRunAwayParams> m_mapRunAwayDefs;
    // data/footprints.json -- character-level 佔格 (doc F8). Keyed by the legend kind, i.e.
    // "monster:golem", so a floor file never has to repeat the same tier for every copy of a type.
    std::map<std::string, sFootprintSpec> m_mapTypeFootprints;
    // NPCs and their events (docs/gameplay/event_editor/08_NPC_DIALOGUE.md, talk_system.h): the NPC files, the events
    // bound to each NPC (in menu order)
    std::map<std::string, talk::sNpcDef> m_mapNpcDefs;
    std::map<std::string, std::vector<talk::sTopic>> m_mapNpcTopics;
    std::map<std::string, sEventDef> m_mapEventDefs;
    std::map<std::string, std::vector<std::string>> m_mapChapterEvents;   // chapter id -> its story events (beats)
    // Q7: stairs locked by an event: event id -> the stairs it opens (floor, target), from every floor spec's `stairs`;
    // loadStairLocks also adds the "go to the stairs" events.
    std::map<std::string, std::vector<sStairUnlock>> m_mapStairUnlocks;
    // data/story/counters.json's state words (insight, resolve, humanity), for the Status tab.
    std::map<std::string, nlohmann::json> m_mapCounterLabels;
    // the tower in climbs and the smith (docs/gameplay/27, 30)
    sWeaponUpgradeRules m_oUpgrade;   // data/weapon_upgrade.json
    sTowerRunRules m_oTowerRules;     // data/tower_run.json
    std::map<std::string, std::vector<std::string>> m_mapChapterFloors;   // a story chapter's floors (story/chapters/<id>.json)
    std::map<std::string, std::string> m_mapChapterTitle;                 // ...and its title's text key
    // the small setting files
    nlohmann::json m_jStage3D;        // data/stage3d.json
    nlohmann::json m_jDebug;          // data/debug.json
};

}  // namespace toms
