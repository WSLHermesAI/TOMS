// stage_core_test.cpp -- the native stage editor's rules (tools/stage_event_editor/core) on the real floors.
//
//   stage_core_test <TOMS folder>
//
// Checks: every floor loads and reads back unchanged (an untouched floor is not "changed"); painting, moving the
// reserved door / stair chars, object settings and undo; the checks and the story check run on every floor; auto-place
// is repeatable and uses the HTML editor's random numbers (values from node); the floor index built here is the one on
// disk, byte for byte (tools/web_editors/floor_index.js wrote it).
#include "event_categories.h"
#include "event_project.h"
#include "stage_checks.h"
#include "stage_project.h"
#include "stage_save.h"
#include "story_flow.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <set>
#include <cstdio>
#include <string>

using namespace stage;

static int g_iChecks = 0;
static int g_iFailed = 0;
#define CHECK(cond, ...) do { ++g_iChecks; if (!(cond)) { ++g_iFailed; \
    std::printf("  FAIL: %s:%d  ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static bool f_Near(double l_dA, double l_dB) { return std::fabs(l_dA - l_dB) < 1e-12; }

static void f_TestRandom() {
    // node: hashStr("1:F02") = 3257597346, then mulberry gives these three
    CHECK(f_HashStr("1:F02") == 3257597346u, "hashStr(1:F02) = %u", f_HashStr("1:F02"));
    auto l_fnR = f_Mulberry(f_HashStr("1:F02"));
    const double l_dA = l_fnR(), l_dB = l_fnR(), l_dC = l_fnR();
    CHECK(f_Near(l_dA, 0.19637801591306925) && f_Near(l_dB, 0.4360330330673605) && f_Near(l_dC, 0.9664091821759939),
          "mulberry(1:F02) = %.17g %.17g %.17g", l_dA, l_dB, l_dC);
    CHECK(f_HashStr("42:F10") == 834627190u, "hashStr(42:F10)");
    auto l_fnR2 = f_Mulberry(f_HashStr("42:F10"));
    CHECK(f_Near(l_fnR2(), 0.28418486448936164), "mulberry(42:F10)");
}

static void f_TestLoad(cProject& l_oP) {
    CHECK(l_oP.m_vFloors.size() == 70, "70 floors (%zu)", l_oP.m_vFloors.size());
    CHECK(!l_oP.m_vEvents.empty() && l_oP.f_Event("ev_common_whisper_old_song"), "events loaded, ev_common_whisper_old_song defined");
    CHECK(!l_oP.m_vSprites.empty(), "sprite names loaded");
    CHECK(l_oP.f_TypeRec("monster:slime") && l_oP.f_TypeRec("item:potion_red"), "type records: slime, potion_red");
    int l_iSame = 0;
    for (const sFloor& l_oF : l_oP.m_vFloors) {
        sStageDoc& l_oD = l_oP.f_Doc(l_oF.m_strId);
        if (!l_oP.f_IsDirty(l_oF.m_strId)) l_iSame++;
        else std::printf("  note: %s reads back changed (stage %s, spec %s)\n", l_oF.m_strId.c_str(),
                         l_oP.f_StageText(l_oD) == l_oD.m_strOrigStage ? "same" : "differs", l_oP.f_SpecText(l_oD) == l_oD.m_strOrigSpec ? "same" : "differs");
        // the file as written by either editor: what this editor would write for it unchanged
        std::string l_strRaw;
        if (f_ReadText(l_oP.f_Abs(l_oF.m_strStagePath), l_strRaw)) CHECK(l_strRaw == l_oD.m_strOrigStage, "%s: written back byte for byte", l_oF.m_strStagePath.c_str());
        if (f_ReadText(l_oP.f_Abs(l_oF.m_strSpecPath), l_strRaw)) CHECK(l_strRaw == l_oD.m_strOrigSpec, "%s: written back byte for byte", l_oF.m_strSpecPath.c_str());
    }
    CHECK(l_iSame == (int)l_oP.m_vFloors.size(), "untouched floors are not changed (%d of %zu)", l_iSame, l_oP.m_vFloors.size());
    CHECK(f_ChangedFiles(l_oP).empty(), "nothing to save after loading (%zu)", f_ChangedFiles(l_oP).size());
}

static void f_TestEdits(cProject& l_oP) {
    sStageDoc& l_oD = l_oP.f_Doc("F02");
    // a free floor cell
    int l_iFx = -1, l_iFy = -1;
    for (int l_iY = 1; l_iY < l_oD.f_Height() - 1 && l_iFx < 0; l_iY++)
        for (int l_iX = 1; l_iX < l_oD.f_Width() - 1; l_iX++) if (l_oD.f_At(l_iX, l_iY) == '.') { l_iFx = l_iX; l_iFy = l_iY; break; }
    CHECK(l_iFx >= 0, "F02 has a free cell");
    l_oP.f_BeginEdit(l_oD);
    CHECK(l_oP.f_PutSem(l_oD, l_iFx, l_iFy, "wall"), "paint a wall");
    CHECK(l_oP.f_CommitEdit(l_oD, "Paint wall"), "the edit is an undo step");
    CHECK(l_oP.f_IsDirty("F02"), "F02 changed");
    CHECK(l_oP.f_Undo(l_oD), "undo");
    CHECK(!l_oP.f_IsDirty("F02"), "after undo F02 is as on disk");
    CHECK(l_oP.f_Redo(l_oD) && l_oP.f_IsDirty("F02"), "redo");
    l_oP.f_Undo(l_oD);

    // an object needs free floor; a monster's footprint; the same object again does nothing
    const sPlaceCheck l_oOnWall = l_oP.f_PlaceCheck(l_oD, 0, 0, "monster:slime");
    CHECK(!l_oOnWall.m_bOk && l_oOnWall.m_eWhy == sPlaceCheck::Wall, "nothing goes on a wall");
    const sPlaceCheck l_oOnFree = l_oP.f_PlaceCheck(l_oD, l_iFx, l_iFy, "item:coin");
    CHECK(l_oOnFree.m_bOk, "an item on free floor");

    // an event the floor does not list is added to its spec
    bool l_bListed = false;
    l_oP.f_BeginEdit(l_oD);
    l_oP.f_PutSem(l_oD, l_iFx, l_iFy, "event:ev_common_whisper_old_song_test", &l_bListed);
    CHECK(l_bListed, "painting an unlisted event lists it");
    l_oP.f_CommitEdit(l_oD, "event");
    l_oP.f_Undo(l_oD);
    CHECK(!l_oP.f_IsDirty("F02"), "undo removes the listed event too");

    // the reserved chars: a door always gets 'y'; whatever used 'y' moves to a free char
    sStageDoc& l_oD3 = l_oP.f_Doc("F03");
    l_oP.f_BeginEdit(l_oD3);
    l_oD3.m_jSt["legend"]["y"] = "item:coin";
    const char l_cYc = l_oP.f_CharFor(l_oD3, "door:yellow");
    CHECK(l_cYc == 'y' && l_oD3.m_jSt["legend"]["y"] == "door:yellow", "door:yellow takes 'y'");
    bool l_bMoved = false;
    for (auto& [l_strC, l_jV] : l_oD3.m_jSt["legend"].items()) if (l_jV == "item:coin" && l_strC != "y") l_bMoved = true;
    CHECK(l_bMoved, "the item that used 'y' moved to another char");
    l_oP.f_CommitEdit(l_oD3, "reserved");
    l_oP.f_Undo(l_oD3);
    CHECK(!l_oP.f_IsDirty("F03"), "undo restores the legend");

    // object settings go with the object: erased with it, kept with a move
    const auto l_optVillager = l_oP.f_Find(l_oD, "npc:blacksmith");
    CHECK(l_optVillager.has_value(), "F02 has the blacksmith");
    if (l_optVillager) {
        l_oP.f_BeginEdit(l_oD);
        l_oD.m_jSt["objects"][std::to_string(l_optVillager->m_iX) + "," + std::to_string(l_optVillager->m_iY)] = Json{{"events", Json::array({"ev_common_whisper_old_song"})}};
        CHECK(cProject::f_ObjOf(l_oD, l_optVillager->m_iX, l_optVillager->m_iY) != nullptr, "object settings set");
        l_oP.f_PutSem(l_oD, l_optVillager->m_iX, l_optVillager->m_iY, "floor");
        CHECK(cProject::f_ObjOf(l_oD, l_optVillager->m_iX, l_optVillager->m_iY) == nullptr, "painting over drops them");
        l_oP.f_CommitEdit(l_oD, "objects");
        l_oP.f_Undo(l_oD);
        CHECK(!l_oP.f_IsDirty("F02"), "undo restores the cell");
    }

    // stable object ids (docs/gameplay/05_SAVE_SYSTEM.md): every saved-state object has a uid, which moves with it; a new object
    // gets a fresh one and a copied (duplicate) uid is replaced
    if (const auto l_optMon = l_oP.f_Find(l_oD, "monster:slime")) {
        const Json* l_pO = cProject::f_ObjOf(l_oD, l_optMon->m_iX, l_optMon->m_iY);
        CHECK(l_pO && l_pO->contains("uid"), "a shipped monster has a uid");
        const std::string l_strUid = l_pO ? l_pO->value("uid", std::string()) : std::string();
        int l_iFx = -1, l_iFy = -1;
        for (int l_iY = 0; l_iY < l_oD.f_Height() && l_iFx < 0; l_iY++)
            for (int l_iX = 0; l_iX < l_oD.f_Width(); l_iX++)
                if (l_oP.f_SemAt(l_oD, l_iX, l_iY) == "floor") { l_iFx = l_iX; l_iFy = l_iY; break; }
        l_oP.f_BeginEdit(l_oD);
        const char l_cCh = l_oD.m_vGrid[(size_t)l_optMon->m_iY][(size_t)l_optMon->m_iX];
        l_oD.m_vGrid[(size_t)l_optMon->m_iY][(size_t)l_optMon->m_iX] = '.';
        l_oD.m_vGrid[(size_t)l_iFy][(size_t)l_iFx] = l_cCh;
        const Json l_jKeep = *cProject::f_ObjOf(l_oD, l_optMon->m_iX, l_optMon->m_iY);
        cProject::f_DropObj(l_oD, l_optMon->m_iX, l_optMon->m_iY);
        l_oD.m_jSt["objects"][std::to_string(l_iFx) + "," + std::to_string(l_iFy)] = l_jKeep;
        l_oP.f_CommitEdit(l_oD, "move");
        const Json* l_pMoved = cProject::f_ObjOf(l_oD, l_iFx, l_iFy);
        CHECK(l_pMoved && l_pMoved->value("uid", std::string()) == l_strUid, "a moved object keeps its uid");
        l_oP.f_Undo(l_oD);
        l_oP.f_BeginEdit(l_oD);
        l_oP.f_PutSem(l_oD, l_iFx, l_iFy, "monster:bat");
        l_oP.f_CommitEdit(l_oD, "new");
        const Json* l_pFresh = cProject::f_ObjOf(l_oD, l_iFx, l_iFy);
        CHECK(l_pFresh && !l_pFresh->value("uid", std::string()).empty() && l_pFresh->value("uid", std::string()) != l_strUid,
              "a new object gets its own uid");
        l_oP.f_BeginEdit(l_oD);
        l_oD.m_jSt["objects"][std::to_string(l_iFx) + "," + std::to_string(l_iFy)]["uid"] = l_strUid;   // as if its entry were copied
        l_oP.f_CommitEdit(l_oD, "dup");
        const Json* l_pDup = cProject::f_ObjOf(l_oD, l_iFx, l_iFy);
        const Json* l_pOrig = cProject::f_ObjOf(l_oD, l_optMon->m_iX, l_optMon->m_iY);
        CHECK(l_pDup && l_pOrig && l_pDup->value("uid", std::string()) != l_pOrig->value("uid", std::string()), "a duplicate uid is replaced");
        l_oP.f_Undo(l_oD);
        l_oP.f_Undo(l_oD);
        CHECK(!l_oP.f_IsDirty("F02"), "undo restores the uids");
    }
}

static void f_TestChecks(cProject& l_oP) {
    int l_iErrors = 0, l_iWarnings = 0;
    for (const sFloor& l_oF : l_oP.m_vFloors)
        for (const sIssue& l_oI : f_Problems(l_oP, l_oP.f_Doc(l_oF.m_strId))) (l_oI.m_eSev == eSev::Error ? l_iErrors : l_iWarnings)++;
    std::printf("  checks: %d errors, %d warnings/info on %zu floors\n", l_iErrors, l_iWarnings, l_oP.m_vFloors.size());
    const std::vector<sStoryRow>& l_vRows = f_StoryCheck(l_oP);
    CHECK(l_vRows.size() == l_oP.m_vFloors.size(), "one story row per floor");
    CHECK(!l_vRows.empty() && l_vRows[0].m_strFid == "F01", "the story starts on F01");
    int l_iSe = 0, l_iSw = 0;
    for (const sStoryRow& l_oR : l_vRows) for (const sIssue& l_oI : l_oR.m_vIssues) (l_oI.m_eSev == eSev::Error ? l_iSe : l_iSw)++;
    std::printf("  story: %d blocking, %d warnings\n", l_iSe, l_iSw);
    CHECK(&f_StoryCheck(l_oP) == &l_vRows, "the story check is cached until an edit");
    CHECK(!f_SafeCells(l_oP, "F02").empty(), "F02 has safe cells");
}

static void f_TestAutoPlace(cProject& l_oP) {
    sStageDoc& l_oD = l_oP.f_Doc("F02");
    const auto l_fnLabel = [](int l_iN) { return "Auto-place " + std::to_string(l_iN); };
    const sAutoPlaceResult l_oA = f_AutoPlace(l_oP, {"F02"}, "all", "7", l_fnLabel);
    const std::vector<std::string> l_vFirst = l_oD.m_vGrid;
    if (l_oA.m_iFloors) l_oP.f_Undo(l_oD);
    CHECK(!l_oP.f_IsDirty("F02"), "auto-place undoes in one step");
    const sAutoPlaceResult l_oB = f_AutoPlace(l_oP, {"F02"}, "all", "7", l_fnLabel);
    CHECK(l_oA.m_iPlaced == l_oB.m_iPlaced && l_oD.m_vGrid == l_vFirst, "the same seed places the same cells (%d placed)", l_oA.m_iPlaced);
    if (l_oB.m_iFloors) l_oP.f_Undo(l_oD);
}

static void f_TestFloorIndex(cProject& l_oP) {
    std::string l_strDisk;
    CHECK(f_ReadText(l_oP.f_Abs("assets/data/events/floor_index.json"), l_strDisk), "floor_index.json exists");
    const std::string l_strBuilt = f_BuildFloorIndex(l_oP.m_strRoot).dump(1, ' ', false, Json::error_handler_t::replace) + "\n";
    CHECK(l_strBuilt == l_strDisk, "the floor index built here matches floor_index.json (%zu vs %zu bytes)", l_strBuilt.size(), l_strDisk.size());
    if (l_strBuilt != l_strDisk) {
        size_t l_nI = 0;
        while (l_nI < l_strBuilt.size() && l_nI < l_strDisk.size() && l_strBuilt[l_nI] == l_strDisk[l_nI]) l_nI++;
        std::printf("  first difference at byte %zu: built ...%s... disk ...%s...\n", l_nI,
                    l_strBuilt.substr(l_nI > 40 ? l_nI - 40 : 0, 80).c_str(), l_strDisk.substr(l_nI > 40 ? l_nI - 40 : 0, 80).c_str());
    }
}

// The event editor's model: loads unchanged, writes nothing until edited, and an edit writes only its file, in the
// format the file already has (the HTML event editor wrote it: JSON.stringify with 2 spaces).
// the story flow (story_flow.h) on the shipped events
void f_TestStoryFlow(const cEventProject& l_oE) {
    cStoryFlow l_oF(l_oE);
    const auto l_fnLink = [&](const char* l_pszA, const char* l_pszB, bool l_bCause) {
        return std::any_of(l_oF.f_Links().begin(), l_oF.f_Links().end(), [&](const sFlowLink& l_oL) { return l_oL.m_strFrom == l_pszA && l_oL.m_strTo == l_pszB && l_oL.m_bCause == l_bCause; });
    };
    CHECK(!l_oF.f_Stories().empty() && l_oF.f_Stories().front() == "main", "the main story comes first");
    CHECK(l_oF.f_StoryOf("ev_c5_cells") == "main" && l_oF.f_StoryOf("ev_bell_rope") == "bell" && l_oF.f_StoryOf("ev_common_cache_wall").empty(), "an event's story");
    l_oF.f_Build("main", "");
    // every event of the story can be reached from its first column, and no link goes back
    std::set<std::string> l_setSeen;
    size_t l_nMembers = 0;
    for (const sFlowNode& l_oN : l_oF.f_Nodes()) if (l_oN.m_bMember) { l_nMembers++; if (l_oN.m_iColumn == 0) l_setSeen.insert(l_oN.m_strId); }
    for (size_t l_nI = 0; l_nI < l_oF.f_Nodes().size(); l_nI++) for (const sFlowLink& l_oL : l_oF.f_Links()) if (l_setSeen.count(l_oL.m_strFrom)) l_setSeen.insert(l_oL.m_strTo);
    size_t l_nReached = 0;
    for (const sFlowNode& l_oN : l_oF.f_Nodes()) if (l_oN.m_bMember) l_nReached += l_setSeen.count(l_oN.m_strId);
    CHECK(l_nMembers >= 20 && l_nReached == l_nMembers, "the main story is one flow (%zu of %zu reached)", l_nReached, l_nMembers);
    CHECK(std::all_of(l_oF.f_Links().begin(), l_oF.f_Links().end(), [&](const sFlowLink& l_oL) { return l_oF.f_Node(l_oL.m_strFrom)->m_iColumn < l_oF.f_Node(l_oL.m_strTo)->m_iColumn; }),
          "every link goes forward");
    CHECK(l_fnLink("ev_c1_greymask", "ev_c2_scarf", false), "F05 then F06: only the order of the floors");
    CHECK(l_fnLink("ev_c3_page1", "ev_c3_ledger_whole", true) && l_fnLink("ev_c3_riddle", "ev_c3_ledger_whole", true), "the pages lead to the whole ledger");
    CHECK(l_fnLink("ev_c4_wyrm", "ev_c4_vision", true), "the wyrm's mission leads to the vision");
    CHECK(l_fnLink("ev_c1_hungry_soldier", "ev_c5_ambush", true) && !l_oF.f_Node("ev_c1_hungry_soldier")->m_bMember, "a side story's choice that changes the main story shows");
    l_oF.f_Build("bell", "");
    CHECK(l_fnLink("ev_bell_ringer_room", "ev_bell_rope", true) && l_fnLink("ev_bell_ringer_room", "ev_bell_clapper", true) && l_fnLink("ev_bell_clapper", "ev_bell_rings", true),
          "the bell's story splits in two and joins again");
    CHECK(l_oF.f_Node("ev_bell_rope")->m_iRow != l_oF.f_Node("ev_bell_clapper")->m_iRow, "the two branches are on two rows");
    l_oF.f_Build("", "ev_common_cache_wall");
    CHECK(l_oF.f_Nodes().size() == 1, "an event of no story stands alone");
}

static void f_TestCategories(cEventProject& l_oE) {
    const cEventCategories l_oC(l_oE);
    const auto l_fnIs = [&](const char* l_pszEvent, std::set<std::string> l_setAll) { return l_oC.f_HasAll(l_pszEvent, l_setAll); };
    CHECK(l_oC.f_Groups().size() == 5 && l_oC.f_Category("main") && l_oC.f_Category("main")->m_bHand && !l_oC.f_Category("lore")->m_bHand, "the groups of categories.json");
    CHECK(l_fnIs("ev_c1_greymask", {"main", "ending", "once"}) && !l_fnIs("ev_c1_greymask", {"side"}), "a main event that changes the ending");
    CHECK(l_fnIs("ev_c1_whetstone", {"side", "weapon_master", "upgrade", "quest"}), "a flag that ends a quest paying a gem is an upgrade");
    CHECK(l_fnIs("ev_c4_vision", {"upgrade", "needs_first", "easy_to_miss"}), "a claimed quest paying a gem, after something else");
    CHECK(l_fnIs("ev_c1_shepherd_key", {"key", "talk", "easy_to_miss"}), "a key by talking");
    CHECK(l_fnIs("ev_c3_ledger_whole", {"automatic", "easy_to_miss"}), "an event that comes by itself");
    CHECK(l_fnIs("ev_c5_ambush", {"item", "hurt", "choice"}), "what a dialogue's choices give counts");
    CHECK(l_fnIs("ev_d_altar", {"random", "repeat"}) && !l_fnIs("ev_d_altar", {"once"}), "the dungeon tower's random event");
    CHECK(l_fnIs("ev_common_cache_wall", {"gold", "heal", "many_floors"}) && !l_fnIs("ev_common_cache_wall", {"lore"}), "a small find");
    CHECK(l_fnIs("ev_common_shard_wandering", {"shard", "lore"}) && l_fnIs("ev_common_trap_rubble", {"hurt"}), "a shard, a trap");
    CHECK(l_fnIs("SwordBuildMonsterDiedEvent", {"weapon", "monster_kill"}) && l_fnIs("Level5MonsterBossDiedEvent", {"chest", "boss_kill"}), "a weapon, a chest");
    CHECK(l_oC.f_Count("unused") == 0 && l_oC.f_Count("no_effect") == 0 && l_oC.f_Count("no_chinese") == 0, "nothing to clean up in the shipped events");
    // two categories: only the events with both, from the lowest floor up
    const std::vector<std::string> l_vBig = l_oC.f_Events({"main", "ending"});
    CHECK(!l_vBig.empty() && (int)l_vBig.size() == l_oC.f_Count("ending", {"main"}) && l_vBig.size() < l_oC.f_Events({"main"}).size(), "main + ending narrows the list");
    CHECK(l_vBig.front() == "ev_c1_greymask" && l_vBig.back() == "ev_c7_star", "from the lowest floor up");
    CHECK(l_oC.f_Events({}).size() == l_oE.m_jS["events"].size(), "no category: every event");
    // the ones set by hand
    CHECK(f_WithCategory(l_oC, Json::array(), "kai", true) == Json({"side", "kai"}), "a story of its own is a side story");
    CHECK(f_WithCategory(l_oC, Json({"main"}), "kai", true) == Json({"main", "kai"}), "a main event keeps the main story");
    CHECK(f_WithCategory(l_oC, Json({"side", "kai", "my_word"}), "kai", false) == Json({"side", "my_word"}), "taken out; an unknown word stays");
    // worked out again after an edit
    l_oE.f_Edit("categories", [&] {
        Json& l_jE = *l_oE.f_Ev("ev_common_whisper_old_song");
        l_jE["categories"] = f_WithCategory(l_oC, l_jE["categories"], "kai", true);
        l_jE["actions"].push_back(Json{{"type", "give"}, {"itemId", "gem_atk"}});
    });
    CHECK(cEventCategories(l_oE).f_HasAll("ev_common_whisper_old_song", {"side", "kai", "upgrade"}), "after an edit");
    const auto l_vW = l_oE.f_LiveWrites({});
    CHECK(l_vW.size() == 1 && Json::parse(l_vW[0].m_strText)["categories"] == Json({"side", "kai"}), "only the ones set by hand are saved");
    l_oE.f_Undo();
}

static void f_TestEvents(const std::string& l_strRoot) {
    cEventProject l_oE;
    std::string l_strErr;
    CHECK(l_oE.f_Load(l_strRoot, l_strErr), "the event project loads (%s)", l_strErr.c_str());
    CHECK(l_oE.m_jS["events"].size() > 100, "events loaded (%zu)", l_oE.m_jS["events"].size());
    CHECK(!l_oE.f_Dirty() && l_oE.f_LiveWrites({}).empty(), "nothing to write after loading");
    // an event is an orphan only when no map has it and no floor lists it
    int l_iOrphans = 0;
    for (const auto& l_oX : l_oE.f_Problems()) if (l_oX.m_strRule == "orphan") { l_iOrphans++; std::printf("  orphan: %s\n", l_oX.m_strId.c_str()); }
    CHECK(l_iOrphans == 0, "every shipped event can appear (%d cannot)", l_iOrphans);
    CHECK(l_oE.f_PlacesOf("ev_c1_hairpin") == std::vector<std::string>{"F01"}, "placed on F01's map");
    CHECK(l_oE.f_PlacesOf("ev_d_sister") == std::vector<std::string>{"M01"} && l_oE.f_PlacesOf("ev_d_altar") == std::vector<std::string>{"dungeon"},
          "the dungeon tower's story map and its random events count too");
    Json l_jLost = l_oE.f_BlankEvent("ev_core_test_lost", "common");
    CHECK(l_oE.f_IsOrphan(l_jLost), "a new event is an orphan until it is placed");
    f_TestStoryFlow(l_oE);
    f_TestCategories(l_oE);
    // every event file is in the format a save writes (so a save changes only the edited lines)
    int l_iSame = 0, l_iFiles = 0;
    for (const auto& l_oEntry : std::filesystem::recursive_directory_iterator(std::filesystem::u8path(l_strRoot + "/assets/data/events"))) {
        const std::string l_strN = l_oEntry.path().filename().u8string();
        if (!l_oEntry.is_regular_file() || l_strN == "floor_index.json" || l_strN == "kinds.json") continue;
        std::string l_strRaw;
        f_ReadText(l_oEntry.path().u8string(), l_strRaw);
        Json l_jJ = Json::parse(l_strRaw, nullptr, false);
        l_iFiles++;
        std::string l_strOut = l_jJ.dump(2) + "\n";
        if (l_strRaw.find("\r\n") != std::string::npos) { std::string l_strC; for (char l_cCh : l_strOut) { if (l_cCh == '\n') l_strC += '\r'; l_strC += l_cCh; } l_strOut = l_strC; }
        if (l_strOut == l_strRaw) l_iSame++; else std::printf("  note: %s would be rewritten differently\n", l_strN.c_str());
    }
    CHECK(l_iFiles > 100 && l_iSame == l_iFiles, "every event file is in the save format (%d of %d)", l_iSame, l_iFiles);
    // a text edit: only its event's file, only that text
    const std::string l_strFile = "assets/data/events/common/ev_common_whisper_old_song.json";
    const std::string l_strKey = (*l_oE.f_Ev("ev_common_whisper_old_song"))["text"].get<std::string>();
    l_oE.f_Edit("text", [&] { l_oE.m_jS["texts"][l_strKey]["en"] = "core test"; });
    auto l_vW = l_oE.f_LiveWrites({});
    CHECK(l_vW.size() == 1 && l_vW[0].m_strPath == l_strFile, "a text edit writes only its event's file");
    if (l_vW.size() == 1) {
        Json l_jA = Json::parse(l_vW[0].m_strBefore), l_jB = Json::parse(l_vW[0].m_strText);
        CHECK(l_jB["text"]["en"] == "core test", "the new text is in it");
        l_jB["text"] = l_jA["text"];
        CHECK(l_jA.dump() == l_jB.dump(), "nothing else in the file changes, and its fields keep their order");
    }
    CHECK(l_oE.f_Undo() && !l_oE.f_Dirty(), "undo restores it");
    // a logic edit: only its event's file
    l_oE.f_Edit("logic", [&] { (*l_oE.f_Ev("ev_common_whisper_old_song"))["actions"].push_back(f_MakeAction("addCounter", "insight", 1)); });
    l_vW = l_oE.f_LiveWrites({});
    CHECK(l_vW.size() == 1 && l_vW[0].m_strPath == l_strFile, "a logic edit writes only its event's file");
    l_oE.f_Undo();
    // a rename: the old file goes, the new one has its words, categories and the fields with no form ("pickup")
    l_oE.f_Edit("rename", [&] { l_oE.f_RenameEvent(*l_oE.f_Ev("ev_common_cache_wall"), "ev_common_core_test"); });
    l_vW = l_oE.f_LiveWrites({});
    bool l_bGone = false, l_bNew = false;
    for (const auto& l_oW : l_vW) {
        if (l_oW.m_strPath == "assets/data/events/common/ev_common_cache_wall.json") l_bGone = l_oW.m_bDelete;
        if (l_oW.m_strPath != "assets/data/events/common/ev_common_core_test.json") continue;
        const Json l_jN = Json::parse(l_oW.m_strText);
        l_bNew = !l_oW.m_bDelete && l_jN["eventId"] == "ev_common_core_test" && l_jN["title"]["en"] == "Supplies in the Wall" && l_jN["pickup"]["gold"] == 12
                 && l_jN.contains("categories");
    }
    CHECK(l_bGone && l_bNew, "a rename deletes the old file and writes the new one with everything in it");
    CHECK(std::none_of(l_vW.begin(), l_vW.end(), [](const auto& l_oW) { return l_oW.m_strPath == "assets/data/text.json"; }), "a rename leaves text.json");
    l_oE.f_Undo();
    // moved to a folder that does not exist: a file there, and the folder in categories.json
    l_oE.f_Edit("move", [&] { l_oE.m_jS["pools"].push_back("core_test"); (*l_oE.f_Ev("ev_common_cache_wall"))["pool"] = "core_test"; });
    l_vW = l_oE.f_LiveWrites({});
    bool l_bListed = false;
    for (const auto& l_oW : l_vW)
        if (l_oW.m_strPath == "assets/data/events/categories.json") {
            const Json l_jN = Json::parse(l_oW.m_strText);
            l_bListed = l_jN["folders"].back()["id"] == "core_test";
        }
    CHECK(l_vW.size() == 3 && l_bListed, "a new folder is added to categories.json (%zu files)", l_vW.size());
    l_oE.f_Undo();
    CHECK(l_oE.f_LiveWrites({}).empty(), "undo: nothing to write");
    // a flag edit: flags.json keeps its hand-aligned lines; only the changed line differs
    if (!l_oE.m_jS["flags"].empty()) {
        const std::string l_strFl = l_oE.m_jS["flags"].begin().key();
        l_oE.f_Edit("flag", [&] { l_oE.m_jS["flags"][l_strFl]["category"] = "core test"; });
        l_vW = l_oE.f_LiveWrites({});
        CHECK(l_vW.size() == 1 && l_vW[0].m_strPath == "assets/data/story/flags.json", "a flag edit writes only flags.json");
        if (l_vW.size() == 1) {
            int l_iChanged = 0;
            for (const auto& [l_cC, l_strL] : f_LineDiff(l_vW[0].m_strBefore, l_vW[0].m_strText)) { (void)l_strL; if (l_cC == '+') l_iChanged++; }
            CHECK(l_iChanged == 1, "one line of flags.json changes (%d)", l_iChanged);
        }
        l_oE.f_Undo();
    }
    // conditions as rows and back
    const Json l_jLeaf = f_RowToLeaf("var:well_clues", ">=", 2);
    CHECK(f_LeafToRow(l_jLeaf).m_strSubj == "var:well_clues" && f_LeafToRow(l_jLeaf).m_strOp == ">=", "a condition row round-trips");
    const Json l_jNotLeaf = f_RowToLeaf("event:ev_common_whisper_old_song", "not", Json());
    CHECK(f_LeafToRow(l_jNotLeaf).m_strOp == "not", "an 'is not done' row round-trips");
    CHECK(f_CondToRows(Json{{"any", Json::array({l_jLeaf, l_jNotLeaf})}}).m_strMode == "any", "any-of rows");
    CHECK(f_CondToRows(Json{{"all", Json::array({Json{{"any", Json::array({l_jLeaf})}}})}}).m_bRaw, "nested logic stays JSON");
    // the validator and the talk preview
    const auto l_vProbs = l_oE.f_Problems();
    std::printf("  event problems: %zu\n", l_vProbs.size());
    sTalkPreview l_oPv;
    l_oPv.f_Reset(l_oE, "villager");
    l_oPv.f_Talk(l_oE, "villager", "en");
    CHECK(!l_oPv.m_vLog.empty(), "the talk preview talks to the villager");
}

// --dump: per floor, the checks and the story issues by severity, and auto-place's cells for seed 7 on F02 -- the
// same lines a script prints from the HTML editor, to compare the two ports.
static int f_Dump(cProject& l_oP) {
    for (const sStoryRow& l_oR : f_StoryCheck(l_oP)) {
        int l_arrPc[3] = {0, 0, 0}, l_arrSc[3] = {0, 0, 0};
        for (const sIssue& l_oI : f_Problems(l_oP, l_oP.f_Doc(l_oR.m_strFid))) l_arrPc[(int)l_oI.m_eSev]++;
        for (const sIssue& l_oI : l_oR.m_vIssues) l_arrSc[(int)l_oI.m_eSev]++;
        std::printf("%s checks %d/%d/%d story %d/%d/%d safe %zu\n", l_oR.m_strFid.c_str(), l_arrPc[0], l_arrPc[1], l_arrPc[2], l_arrSc[0], l_arrSc[1], l_arrSc[2],
                    f_SafeCells(l_oP, l_oR.m_strFid).size());
    }
    f_AutoPlace(l_oP, {"F02"}, "all", "7", [](int l_iN) { return std::to_string(l_iN); });
    const sStageDoc& l_oD = l_oP.f_Doc("F02");
    for (int l_iY = 0; l_iY < l_oD.f_Height(); l_iY++)
        for (int l_iX = 0; l_iX < l_oD.f_Width(); l_iX++)
            if (l_oP.f_SemAt(l_oD, l_iX, l_iY).rfind("event:", 0) == 0) std::printf("F02 %s %d,%d\n", l_oP.f_SemAt(l_oD, l_iX, l_iY).c_str(), l_iX, l_iY);
    return 0;
}

int main(int l_iArgc, char** l_pArgv) {
    if (l_iArgc < 2) { std::printf("usage: stage_core_test <TOMS folder> [--dump]\n"); return 2; }
    cProject l_oP;
    std::string l_strErr;
    if (!l_oP.f_Load(l_pArgv[1], l_strErr)) { std::printf("cannot load %s: %s\n", l_pArgv[1], l_strErr.c_str()); return 1; }
    if (l_iArgc > 2 && std::string(l_pArgv[2]) == "--dump") return f_Dump(l_oP);
    if (l_iArgc > 2 && std::string(l_pArgv[2]) == "--dump-write") {   // three edits, then what Save would write (vs the HTML editor)
        cEventProject l_oE;
        if (!l_oE.f_Load(l_pArgv[1], l_strErr)) return 1;
        (*l_oE.f_Ev("ev_common_whisper_old_song"))["actions"].push_back(f_MakeAction("addCounter", "insight", 1));
        l_oE.m_jS["texts"][(*l_oE.f_Ev("ev_common_whisper_old_song"))["text"].get<std::string>()]["en"] = "port check";
        l_oE.m_jS["flags"][l_oE.m_jS["flags"].begin().key()]["category"] = "port check";
        for (const auto& l_oF : l_oE.f_LiveWrites({})) std::fputs(("=== " + l_oF.m_strPath + "\n" + l_oF.m_strText).c_str(), stdout);
        return 0;
    }
    if (l_iArgc > 2 && std::string(l_pArgv[2]) == "--dump-events") {   // one line per event problem, sorted (vs the HTML editor)
        cEventProject l_oE;
        if (!l_oE.f_Load(l_pArgv[1], l_strErr)) return 1;
        std::vector<std::string> l_vLines;
        for (const sEvProblem& l_oX : l_oE.f_Problems()) l_vLines.push_back(l_oX.m_strRule + " " + l_oX.m_strId);
        std::sort(l_vLines.begin(), l_vLines.end());
        for (const std::string& l_strL : l_vLines) std::fputs((l_strL + "\n").c_str(), stdout);
        return 0;
    }
    if (l_iArgc > 2 && std::string(l_pArgv[2]) == "--dump-categories") {   // "<event> <category> <category> ..." (docs event_editor/10)
        cEventProject l_oE;
        if (!l_oE.f_Load(l_pArgv[1], l_strErr)) return 1;
        const cEventCategories l_oC(l_oE);
        for (const std::string& l_strId : l_oC.f_Events({})) {
            std::string l_strL = l_strId;
            for (const std::string& l_strC : l_oC.f_Of(l_strId)) l_strL += " " + l_strC;
            std::fputs((l_strL + "\n").c_str(), stdout);
        }
        return 0;
    }
    f_TestRandom();
    f_TestLoad(l_oP);
    f_TestEdits(l_oP);
    f_TestChecks(l_oP);
    f_TestAutoPlace(l_oP);
    f_TestFloorIndex(l_oP);
    f_TestEvents(l_pArgv[1]);
    std::printf("stage_core_test: %d checks, %d failed\n", g_iChecks, g_iFailed);
    return g_iFailed ? 1 : 0;
}
