// floor_scenery_test.cpp -- floor_scenery.h (docs/gameplay/44_FLOOR_SCENERY.md): the same floor twice alike, two floors not; what must
// stay level or dry does; a nook is a wall with one open side; and the shipped data: every piece it names is in the kit, every line in
// text.json, every sound in the manifest. Runs from assets/. Exits 0 on success.
#include "floor_scenery.h"

#include <json.hpp>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

static std::string f_ReadText(const std::string& l_strPath) {
    std::ifstream l_oF(l_strPath, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(l_oF), std::istreambuf_iterator<char>());
}

static toms::sSceneryFloor f_Floor(const std::string& l_strId, const std::string& l_strLook) {
    toms::sSceneryFloor l_oF;
    l_oF.m_strId = l_strId;
    l_oF.m_strLook = l_strLook;
    l_oF.m_vRows = {"###############", "#.....#.......#", "#.....#.......#", "#.....#...U...#", "#.............#", "####.#######.##",
                    "#.............#", "#.............#", "#.....D.......#", "#.............#", "###############"};
    l_oF.m_vFlat = {{4, 5}, {12, 5}};
    l_oF.m_vTaken = {{2, 2}, {9, 7}, {3, 9}};
    return l_oF;
}

static std::string f_Row(const toms::cFloorScenery& l_oS) {
    nlohmann::json l_jFloor = nlohmann::json::object(), l_jProps = nlohmann::json::array();
    l_oS.f_AddToRow(l_jFloor, l_jProps);
    return l_jFloor.dump() + l_jProps.dump();
}

int main() {
    const nlohmann::json l_jStage = nlohmann::json::parse(f_ReadText("data/stage3d.json"), nullptr, false);
    CHECK(l_jStage.is_object() && l_jStage.contains("scenery"), "stage3d.json has a scenery");
    if (g_iFail) return 1;
    const nlohmann::json& l_jS = l_jStage["scenery"];
    toms::cFloorScenery l_oS;
    CHECK(!l_oS.f_Build(f_Floor("F01", "wood")), "nothing loaded: no scenery");
    CHECK(l_oS.f_GroundAt(3.5f, 3.5f) == 0.0f, "no scenery: the ground is level");
    l_oS.f_Load(l_jS);

    // ---- the pieces the kit has ----
    const std::string l_strGlb = f_ReadText("media/" + l_jS["model"].get<std::string>());
    CHECK(l_strGlb.size() > 20, "the kit is there");
    if (g_iFail) return 1;
    const uint32_t l_uJson = (uint8_t)l_strGlb[12] | (uint8_t)l_strGlb[13] << 8 | (uint8_t)l_strGlb[14] << 16 | (uint32_t)(uint8_t)l_strGlb[15] << 24;
    const nlohmann::json l_jKit = nlohmann::json::parse(l_strGlb.substr(20, l_uJson), nullptr, false);
    std::set<std::string> l_setPieces;
    for (const auto& l_jN : l_jKit["nodes"]) l_setPieces.insert(l_jN["name"].get<std::string>());
    for (const char* l_pszP : {"box_base", "box_lid", "band_base", "band_lid"}) CHECK(l_setPieces.count(l_pszP), std::string("the kit has ") + l_pszP);

    // ---- the data ----
    const nlohmann::json l_jText = nlohmann::json::parse(f_ReadText("data/text.json"), nullptr, false), l_jRes = nlohmann::json::parse(f_ReadText("media/resources.json"), nullptr, false);
    for (auto l_itL = l_jS["looks"].begin(); l_itL != l_jS["looks"].end(); ++l_itL) {
        CHECK(l_jStage["looks"].contains(l_itL.key()), "scenery look " + l_itL.key() + " is a look");
        for (const char* l_pszK : {"things", "wallThings", "waterThings", "seaThings"})
            if (l_itL->contains(l_pszK)) for (auto l_itP = (*l_itL)[l_pszK].begin(); l_itP != (*l_itL)[l_pszK].end(); ++l_itP) CHECK(l_setPieces.count(l_itP.key()), l_itL.key() + ": no piece " + l_itP.key());
        for (const char* l_pszK : {"liquid", "sea"}) CHECK(l_jS["liquids"].contains(l_itL->value(l_pszK, std::string())), l_itL.key() + ": its " + l_pszK + " is a liquid");
        for (const auto& l_jN : (*l_itL)["nooks"]) CHECK(l_jS["nooks"].contains(l_jN.get<std::string>()), l_itL.key() + ": nook " + l_jN.get<std::string>());
    }
    for (auto l_itL = l_jStage["looks"].begin(); l_itL != l_jStage["looks"].end(); ++l_itL) CHECK(l_jS["looks"].contains(l_itL.key()), "look " + l_itL.key() + " has its scenery");
    for (auto l_itN = l_jS["nooks"].begin(); l_itN != l_jS["nooks"].end(); ++l_itN) {
        CHECK(l_setPieces.count(l_itN.key()), "nook piece " + l_itN.key());
        CHECK(!(*l_itN)["lines"].empty(), l_itN.key() + " has a line");
        for (const auto& l_jT : (*l_itN)["lines"]) CHECK(l_jText["strings"].contains(l_jT.get<std::string>()), "text " + l_jT.get<std::string>());
        CHECK(l_jRes.dump().find("\"" + (*l_itN)["sound"].get<std::string>() + "\"") != std::string::npos, l_itN.key() + ": its sound");
    }

    // ---- the layout ----
    for (auto l_itL = l_jS["looks"].begin(); l_itL != l_jS["looks"].end(); ++l_itL) {
        const std::string l_strLook = l_itL.key();
        const nlohmann::json& l_jLook = *l_itL;
        const bool l_bMazeOnly = l_jLook.value("mazeThings", false);   // name-ok (the dungeon tower's themes: level ground, no nooks)
        toms::sSceneryFloor l_oF = f_Floor("F07", l_strLook);
        CHECK(l_oS.f_Build(l_oF), l_strLook + " builds");
        const std::string l_strOne = f_Row(l_oS);
        int l_iPools = 0, l_iRaised = 0;
        for (int l_iY = 0; l_iY < (int)l_oF.m_vRows.size(); l_iY++)
            for (int l_iX = 0; l_iX < (int)l_oF.m_vRows[0].size(); l_iX++) {
                const char l_cL = l_oS.f_LevelAt(l_iX, l_iY), l_cC = l_oF.m_vRows[(size_t)l_iY][(size_t)l_iX];
                l_iPools += l_cL == 'p';
                l_iRaised += l_cL == 'r';
                if (l_cC == '#') CHECK(l_cL == '.' || l_cL == 'n', l_strLook + ": a wall is no pool");
                if (l_cC == 'U' || l_cC == 'D')
                    for (int l_iK = 0; l_iK < 9; l_iK++) { const char l_cN = l_oS.f_LevelAt(l_iX + l_iK % 3 - 1, l_iY + l_iK / 3 - 1); CHECK(l_cN == '.' || l_cN == 'n', l_strLook + ": level round the stairs"); }
            }
        CHECK(l_bMazeOnly || (l_iPools > 0 && l_iRaised > 0), l_strLook + ": it has pools and raised ground");
        for (const glm::ivec2& l_v2C : l_oF.m_vFlat) CHECK(l_oS.f_LevelAt(l_v2C.x, l_v2C.y + 1) == '.', l_strLook + ": level beside a door");
        for (const glm::ivec2& l_v2C : l_oF.m_vTaken) CHECK(l_oS.f_LevelAt(l_v2C.x, l_v2C.y) != 'p', l_strLook + ": no box in the water");
        CHECK((l_bMazeOnly || !l_oS.f_Nooks().empty()) && l_oS.f_Nooks().size() <= 3, l_strLook + ": its nooks");
        for (const toms::sNook& l_oN : l_oS.f_Nooks()) {
            CHECK(l_oF.m_vRows[(size_t)l_oN.m_v2Cell.y][(size_t)l_oN.m_v2Cell.x] == '#', "a nook is a wall");
            CHECK(l_oF.m_vRows[(size_t)l_oN.m_v2Front.y][(size_t)l_oN.m_v2Front.x] == '.', "its front is open");
            CHECK(l_oS.f_NookKind(l_oN.m_strPiece) != nullptr && l_oS.f_NookAt(l_oN.m_v2Cell.x, l_oN.m_v2Cell.y) == &l_oN, "a nook's kind is known");
        }
        // the ground meets itself at each edge between two open tiles, and is level in a tile's middle
        for (float l_fX = 1.0f; l_fX < 14.0f; l_fX += 1.0f)
            CHECK(std::fabs(l_oS.f_GroundAt(l_fX - 0.0005f, 7.5f) - l_oS.f_GroundAt(l_fX + 0.0005f, 7.5f)) < 0.01f || l_fX < 2.0f || l_fX > 13.0f, l_strLook + ": no jump over a step");
        l_oS.f_Build(l_oF);
        CHECK(f_Row(l_oS) == l_strOne, l_strLook + ": the same floor looks the same");
        l_oS.f_Build(f_Floor("F08", l_strLook));
        CHECK(f_Row(l_oS) != l_strOne, l_strLook + ": another floor looks different");
        l_oF.m_bSmooth = true;   // a maze's smooth walls: no nooks, and a sea only where its ground drops into one
        l_oS.f_Build(l_oF);
        const bool l_bShore = l_jLook.value("shoreDrop", 0.0f) > 0.0f;   // name-ok
        CHECK(l_oS.f_Nooks().empty(), l_strLook + ": a maze has no nook");
        CHECK((f_Row(l_oS).find("\"sea\"") != std::string::npos) == l_bShore && (f_Row(l_oS).find("\"shoreDrop\"") != std::string::npos) == l_bShore, l_strLook + ": a maze's sea, only with a shore");
    }

    // ---- an item's box ----
    CHECK(l_oS.f_BoxColor("gem_atk") != l_oS.f_BoxColor("gem_def"), "the two gems' boxes differ");
    CHECK(l_oS.f_BoxColor("key_vault") != l_oS.f_BoxColor("key_yellow"), "a special key's box is not the yellow key's");
    CHECK(l_oS.f_BoxColor("no_such_item") == l_oS.f_BoxColor("other"), "an unknown item's box: other");
    if (g_iFail == 0) std::printf("floor_scenery_test: ok\n");
    return g_iFail ? 1 : 0;
}
