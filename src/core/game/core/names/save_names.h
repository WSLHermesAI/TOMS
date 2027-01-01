// save_names.h -- the save folder's files and fields, and data/save.json's (docs/gameplay/55). Small headers by area: docs/project/17.
#pragma once

namespace toms::field {
inline constexpr const char g_pszQuietSeconds[]   = "quietSeconds";     // data/save.json
inline constexpr const char g_pszMaxWaitSeconds[] = "maxWaitSeconds";
inline constexpr const char g_pszSaveFiles[]      = "files";            // the index: each file's save number
inline constexpr const char g_pszSaveData[]       = "data";             // a category file: what it holds
inline constexpr const char g_pszListOrder[]      = "listOrder";        // an event file: where its lists' entries stand in the whole list
inline constexpr const char g_pszDataNames[]      = "dataNames";        // tower_run.json, a story: its flags, variables and choices begin so
}  // namespace toms::field

namespace toms::save_file {
// a slot's files, without ".json"; those that end in "_" get the tower's or the town's name
inline constexpr const char g_pszStart[]  = "Slot";          // every file of a slot begins so
inline constexpr const char g_pszIndex[]  = "SlotIndex";
inline constexpr const char g_pszHero[]   = "SlotHero";
inline constexpr const char g_pszStage[]  = "SlotStage_";
inline constexpr const char g_pszEvent[]  = "SlotEvent_";
inline constexpr const char g_pszShared[] = "SlotShared";    // of no single tower: people talked to, missions
inline constexpr const char g_pszTown[]   = "SlotTown_";
inline constexpr const char g_pszMeta[]   = "SlotMeta";
inline constexpr const char g_pszExt[]    = ".json";
inline constexpr const char g_pszTmp[]    = ".tmp.json";
inline constexpr const char g_pszBackup[] = ".backup.json";
inline constexpr const char g_pszFolder[] = "slot";          // + the slot's number (and, before the folders, ".json")
}  // namespace toms::save_file

namespace toms::tower_id {
inline constexpr const char g_pszFirst[]   = "orphan";       // the first tower, and its town (tower_run.json "stories")
inline constexpr const char g_pszDungeon[] = "dungeon";
}  // namespace toms::tower_id

namespace toms::key_prefix {
inline constexpr const char g_pszTownData[] = "town.";       // the run's flags and variables of the town
}  // namespace toms::key_prefix
