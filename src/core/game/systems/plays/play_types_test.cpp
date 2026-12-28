// play_types_test.cpp -- the play types of docs/gameplay/17 §4-5: the swipe tiers (gesture.h), a cue with more time
// (cue_track.h), gesture prompts, DEX and the free modes (touch_play.h), a free mode as data (special_moves.h).
// Exits 0 on success.
#include "battle_cells.h"
#include "cue_track.h"
#include "gesture.h"
#include "special_moves.h"
#include "touch_play.h"
#include "weapon_play.h"

#include <cmath>
#include <cstdio>

using namespace toms;

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

static std::vector<glm::vec2> f_Polyline(const std::vector<glm::vec2>& l_vCorners, glm::vec2 l_v2At, float l_fSize) {
    std::vector<glm::vec2> l_vV;
    for (size_t l_nK = 1; l_nK < l_vCorners.size(); l_nK++)
        for (int l_iS = 0; l_iS < 10; l_iS++) l_vV.push_back(l_v2At + (l_vCorners[l_nK - 1] + (l_vCorners[l_nK] - l_vCorners[l_nK - 1]) * (l_iS / 10.0f)) * l_fSize);
    l_vV.push_back(l_v2At + l_vCorners.back() * l_fSize);
    return l_vV;
}

static void f_Swipe(cTouchPlay& l_oP, float l_fX, float l_fY, float l_fDeg, float l_fLen) {
    const float l_fA = l_fDeg * 3.14159265f / 180.0f;
    l_oP.f_Pointer(0, l_fX, l_fY);
    l_oP.f_Pointer(1, l_fX + std::cos(l_fA) * l_fLen * 0.5f, l_fY + std::sin(l_fA) * l_fLen * 0.5f);
    l_oP.f_Pointer(2, l_fX + std::cos(l_fA) * l_fLen, l_fY + std::sin(l_fA) * l_fLen);
}

int main() {
    const glm::vec4 l_v4Area(500, 100, 300, 200);
    {   // the swipe tiers (17 §4.2): any place, size and direction
        const std::vector<glm::vec2> l_vV = f_Polyline({{0, 0}, {0.4f, 1}, {1, 0}}, {50, 50}, 150);
        CHECK(f_MatchGesture(l_vV, "v"), "a tick is a V");
        std::vector<glm::vec2> l_vTurned;
        for (glm::vec2 l_v2P : l_vV) l_vTurned.push_back({300.0f - l_v2P.y, 40.0f + l_v2P.x});
        CHECK(f_MatchGesture(l_vTurned, "v"), "a V on its side too");
        CHECK(!f_MatchGesture(f_Polyline({{0, 0}, {1, 0}}, {0, 0}, 200), "v"), "a straight line is no V");
        std::vector<glm::vec2> l_vLong;   // a long stroke is drawn in a few pieces, end to end (each is an element of the UI)
        for (int l_iK = 0; l_iK < 1000; l_iK++) l_vLong.push_back({(float)l_iK, 0.0f});
        const std::vector<glm::vec2> l_vThin = toms::f_ThinStroke(l_vLong);
        CHECK(l_vThin.size() == toms::g_nStrokePieces + 1 && l_vThin.front() == l_vLong.front() && l_vThin.back() == l_vLong.back(), "at most 24 pieces");
        CHECK(toms::f_ThinStroke({{0, 0}, {5, 5}}).size() == 2, "a short one as it is");
        for (int l_iTurn = 0; l_iTurn < 8; l_iTurn++) {   // the Nike-like tick the prompt shows, in each of its eight turns, drawn either way
            const float l_fA = (float)l_iTurn * 45.0f * 3.14159265f / 180.0f;
            std::vector<glm::vec2> l_vTurnedTick;
            for (glm::vec2 l_v2P : f_ShapeCorners("v")) {
                const glm::vec2 l_v2D = l_v2P - glm::vec2(0.5f);
                l_vTurnedTick.push_back(glm::vec2(0.5f) + glm::vec2(l_v2D.x * std::cos(l_fA) - l_v2D.y * std::sin(l_fA), l_v2D.x * std::sin(l_fA) + l_v2D.y * std::cos(l_fA)));
            }
            const std::vector<glm::vec2> l_vStroke = f_Polyline(l_vTurnedTick, {200, 200}, 150);
            CHECK(f_MatchGesture(l_vStroke, "v"), "a tick in any of the eight turns");
            CHECK(f_MatchGesture(std::vector<glm::vec2>(l_vStroke.rbegin(), l_vStroke.rend()), "v"), "and drawn from its other end");
        }
        CHECK(!f_MatchGesture(f_Polyline({{0, 0}, {1, 0}, {0, 0.01f}}, {0, 0}, 200), "v"), "straight back along itself is no V");
        const std::vector<glm::vec2> l_vM = f_Polyline(f_ShapeCorners("m"), {10, 10}, 200);
        CHECK(f_MatchGesture(l_vM, "m") && !f_MatchGesture(l_vM, "v") && !f_MatchGesture(l_vM, "square"), "an M is an M only");
        CHECK(!f_MatchGesture(l_vV, "m"), "a V is no M");
        for (int l_iStart = 0; l_iStart < 4; l_iStart++) {   // any of the four corners, either way round
            const std::vector<glm::vec2> l_vC = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
            std::vector<glm::vec2> l_vOne, l_vTwo;
            for (int l_iK = 0; l_iK <= 4; l_iK++) { l_vOne.push_back(l_vC[(size_t)((l_iStart + l_iK) % 4)]); l_vTwo.push_back(l_vC[(size_t)((l_iStart + 4 - l_iK) % 4)]); }
            CHECK(f_MatchGesture(f_Polyline(l_vOne, {30, 30}, 180), "square"), "a square from any corner");
            CHECK(f_MatchGesture(f_Polyline(l_vTwo, {30, 30}, 180), "square"), "the other way round");
        }
        CHECK(!f_MatchGesture(f_Polyline({{0, 0}, {1, 0}, {1, 1}, {0, 1}}, {0, 0}, 180), "square"), "three sides: not closed");
        CHECK(!f_MatchGesture(l_vM, "square"), "an M is no square");
        // a hand's corner: a little shake does not add a part
        std::vector<glm::vec2> l_vShaky = l_vV;
        for (size_t l_nI = 0; l_nI < l_vShaky.size(); l_nI++) l_vShaky[l_nI].y += (l_nI % 2 ? 2.0f : -2.0f);
        CHECK(f_MatchGesture(l_vShaky, "v"), "a shaky V");
        // DEX: a wide V fails, then passes with the extra angle
        const std::vector<glm::vec2> l_vWide = f_Polyline({{0, 0}, {0.5f, 0.3f}, {1, 0.1f}}, {0, 0}, 300);
        CHECK(!f_MatchGesture(l_vWide, "v", -20.0f) && f_MatchGesture(l_vWide, "v", 15.0f), "DEX widens a gesture's angles");
        CHECK(f_GestureTier("way") == 1 && f_GestureTier("v") == 2 && f_GestureTier("m") == 3 && f_GestureTier("square") == 4 && f_GestureTier("triangle") == 0, "the tiers");
    }
    {   // a cue with more time: its window lasts that much longer
        sCueTiming l_oTm;
        cCueTrack l_oC;
        l_oC.f_Start(2, l_oTm, {400});
        l_oC.f_Update(1200);
        CHECK(l_oC.f_Open() && l_oC.f_Index() == 0, "1000 + 400: still open at 1200");
        CHECK(l_oC.f_Update(300) == 1 && l_oC.f_Index() == 1, "closed at 1400");
    }
    // 5. Gesture prompts (17 §4.2): the tick in a swipe play, with its own extra time; DEX widens the corners.
    {
        sTouchPlaySettings l_oS;
        l_oS.m_vSliceCues = {"v"};
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eSWIPE_WAY, 1, false, l_v4Area, 2, l_oS);
        l_oP.f_Update(1200);   // past the plain 1000 ms: a V has 400 more
        CHECK(l_oP.f_Cues().f_Open(), "a V has more time");
        l_oP.f_Pointer(0, 600, 200);
        for (int l_iK = 1; l_iK <= 10; l_iK++) l_oP.f_Pointer(1, 600.0f + 6.0f * l_iK, 200.0f + 12.0f * l_iK);
        for (int l_iK = 1; l_iK <= 10; l_iK++) l_oP.f_Pointer(1, 660.0f + 12.0f * l_iK, 320.0f - 16.0f * l_iK);
        l_oP.f_Pointer(2, 780, 160);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_iHits == 1, "a V drawn: the prompt cut");
    }
    {
        sTouchPlaySettings l_oS;
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eSWIPE_GESTURE, 2, false, l_v4Area, 2, l_oS);
        CHECK(l_oP.f_CueKind(0) == "v" && l_oP.f_CueKind(1) == "v", "a gesture play asks for V by itself");
        l_oP.f_Update(600);
        f_Swipe(l_oP, 600, 200, 0.0f, 200);   // a straight swipe
        CHECK(l_oP.f_Index() == 1 && l_oP.f_Result().m_iHits == 0, "a straight swipe is a wrong answer");
    }
    {
        sTouchPlaySettings l_oS;
        l_oS.m_fShapeCornerRadius = 40.0f;
        l_oS.m_fCornerBonus = 0.5f;
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eDRAW_SHAPE, 0, true, l_v4Area, 1, l_oS);
        const auto& l_vPts = l_oP.f_Trace().f_Points();
        l_oP.f_Pointer(0, l_vPts[0].x + 55.0f, l_vPts[0].y);   // 55 > 40, but within 60
        l_oP.f_Pointer(1, l_vPts[1].x, l_vPts[1].y);
        CHECK(l_oP.f_Index() == 1, "DEX: the corners are bigger");
    }
    // 6. Free modes (17 §5): any swipe or tap counts until the time is up.
    {
        sTouchPlaySettings l_oS;
        l_oS.m_iFreeTimeMs = 3000;
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eFREE_SWIPE, 1, true, l_v4Area, 1, l_oS);
        CHECK(l_oP.f_Started() && l_oP.f_Running(), "it runs at once");
        for (int l_iK = 0; l_iK < 8; l_iK++) f_Swipe(l_oP, 100.0f + 10.0f * l_iK, 500, 45.0f * l_iK, 60);
        l_oP.f_Pointer(0, 300, 300); l_oP.f_Pointer(2, 303, 300);   // too short: not a swipe
        CHECK(l_oP.f_Hits() == 8 && l_oP.f_Running() && l_oP.f_TakeHits().size() == 8, "any way, anywhere, no limit; each a hit at once");
        l_oP.f_Update(2900);
        f_Swipe(l_oP, 100, 100, 0.0f, 60);
        CHECK(l_oP.f_Running() && l_oP.f_Hits() == 9, "still in time");
        l_oP.f_Update(100);
        f_Swipe(l_oP, 100, 100, 0.0f, 60);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_iHits == 9 && l_oP.f_Result().m_iPoints == 9 && !l_oP.f_Result().m_bFailed, "time up: what was done is the whole");
    }
    {
        sTouchPlaySettings l_oS;
        l_oS.m_iFreeTimeMs = 2000;
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eFREE_SHOT, 1, true, l_v4Area, 1, l_oS);
        f_Swipe(l_oP, 10, 700, 90.0f, 40);   // far from the monster: it still hits
        const auto l_vHits = l_oP.f_TakeHits();
        CHECK(l_vHits.size() == 1 && l_vHits[0].m_bOk && l_vHits[0].m_fX == 650.0f && l_vHits[0].m_fY == 200.0f, "a free shot always lands on the monster");
    }
    {
        sTouchPlaySettings l_oS;
        l_oS.m_iFreeTimeMs = 2000;
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eFREE_TAP, 1, true, l_v4Area, 1, l_oS);
        for (int l_iK = 0; l_iK < 5; l_iK++) { l_oP.f_Pointer(0, 20.0f * l_iK, 700); l_oP.f_Pointer(2, 20.0f * l_iK, 700); }
        CHECK(l_oP.f_Hits() == 5, "any tap anywhere");
        l_oP.f_Update(2000);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_iHits == 5, "time up");
    }
    {
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eFREE_TAP, 1, true, l_v4Area, 1);
        l_oP.f_Update(5000);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_bFailed && l_oP.f_Result().m_iHits == 0, "nothing done: a miss");
    }
    {   // how the combo grows (17 §19): out of order in the file, the highest reached counts
        const sWeaponPlay l_oW = f_WeaponPlayFromJson("x", nlohmann::json::parse(R"({ "comboKeep": true, "comboTiers": [
          { "from": 3, "clip": "attack_3", "fx": "f3", "feel": "great" }, { "from": 1, "clip": "attack" }, { "from": 2, "clip": "attack_2" } ] })"));
        CHECK(l_oW.m_bComboKeep && !l_oW.f_ComboTierAt(0), "no hits: no row");
        CHECK(l_oW.f_ComboTierAt(1)->m_strClip == "attack" && l_oW.f_ComboTierAt(2)->m_strClip == "attack_2", "the rows in turn");
        CHECK(l_oW.f_ComboTierAt(9)->m_strClip == "attack_3" && l_oW.f_ComboTierAt(9)->m_strFx == "f3" && l_oW.f_ComboTierAt(9)->m_strFeel == "great", "past the last: the last");
        const sWeaponPlay l_oNone = f_WeaponPlayFromJson("y", nlohmann::json::object());
        CHECK(!l_oNone.m_bComboKeep && !l_oNone.f_ComboTierAt(5), "a weapon without rows: the plain clip");
    }
    {   // weapon EXP (17 §19): 5, then each level double
        const sWeaponPlay l_oW = f_WeaponPlayFromJson("x", nlohmann::json::parse(R"({ "levelExp": { "first": 5, "scale": 2 },
          "levels": [ { "lv": 1, "points": 3 }, { "lv": 10, "points": 5 } ] })"));
        CHECK(f_ExpToNextLevel(l_oW, 1) == 5 && f_ExpToNextLevel(l_oW, 2) == 10 && f_ExpToNextLevel(l_oW, 3) == 20 && f_ExpToNextLevel(l_oW, 9) == 1280, "each level double");
        CHECK(f_ExpToNextLevel(l_oW, 10) == 0 && f_WeaponMaxLevel(l_oW) == 10, "the top");
        CHECK(f_WeaponLevelFromExp(l_oW, 0) == 1 && f_WeaponLevelFromExp(l_oW, 4) == 1 && f_WeaponLevelFromExp(l_oW, 5) == 2 && f_WeaponLevelFromExp(l_oW, 14) == 2 && f_WeaponLevelFromExp(l_oW, 15) == 3, "the level from the EXP");
        CHECK(f_WeaponLevelFromExp(l_oW, 999999) == 10, "stops at the top");
        CHECK(f_WeaponExpForLevel(l_oW, 1) == 0 && f_WeaponExpForLevel(l_oW, 3) == 15 && f_WeaponExpForLevel(l_oW, 10) == 2555, "the whole EXP to a level");
        for (int l_iLv = 1; l_iLv <= 10; l_iLv++) CHECK(f_WeaponLevelFromExp(l_oW, f_WeaponExpForLevel(l_oW, l_iLv)) == l_iLv, "a level's EXP reaches that level");
        const sWeaponPlay l_oLater = f_WeaponPlayFromJson("x", nlohmann::json::parse(R"({ "levelExp": { "first": 5, "scale": 2, "more": [1200, 1500] },
          "levels": [ { "lv": 1, "points": 3 }, { "lv": 12, "points": 5 } ] })"));   // the last levels say their own need (docs/gameplay/49 §6.3)
        CHECK(f_ExpToNextLevel(l_oLater, 9) == 1280 && f_ExpToNextLevel(l_oLater, 10) == 1200 && f_ExpToNextLevel(l_oLater, 11) == 1500 && f_ExpToNextLevel(l_oLater, 12) == 0, "more: the last levels' own needs");
        CHECK(f_WeaponLevelFromExp(l_oLater, 2555 + 1199) == 10 && f_WeaponLevelFromExp(l_oLater, 2555 + 1200) == 11, "level 11 at its own need");
        const sWeaponPlay l_oMany = f_WeaponPlayFromJson("y", nlohmann::json::parse(R"({ "levels": [ { "lv": 1, "points": 7 } ] })"));
        CHECK(f_WeaponLevelEntry(l_oMany, 1).m_iPoints == 7, "the file decides how many points: no limit in code");
        cTouchPlay l_oSeven;
        l_oSeven.f_Start(ePlayType::eSEQUENCE_CLICK, 7, false, glm::vec4(100, 100, 700, 500), 3);
        CHECK(l_oSeven.f_Circles().size() == 7 && l_oSeven.f_Points() == 7, "seven circles");
        const sWeaponPlayTable l_oT = f_LoadWeaponPlay("data/weapon_play.json");
        CHECK(!l_oT.m_mapWeapons.empty(), "the shipped weapons");
        for (const auto& [l_strId, l_oOne] : l_oT.m_mapWeapons) CHECK(f_WeaponMaxLevel(l_oOne) >= 10 && f_ExpToNextLevel(l_oOne, 1) == 5, "every weapon has ten levels, from 5 EXP");
    }
    {   // the cells (19 §2.1): a shape's variant reaches the hero when one can; steps stop at the edges
        const sCellRules l_oR = f_CellRulesFromJson(nlohmann::json::parse(R"({ "cells": { "warnMs": 900, "start": 1,
          "shapes": { "near": [[0, 1, 2]], "line": [[0, 3], [1, 4], [2, 5]], "fan": [[0, 1, 2, 3, 5]] } } })"));
        CHECK(l_oR.m_iWarnMs == 900 && l_oR.m_iStart == 1 && l_oR.m_mapShapes.size() == 3, "the rules from the file");
        CHECK(f_PickDanger(l_oR, "near", 4, 0.5f) == 0b000111u, "near: the near row, the hero clear of it");
        for (int l_iHero = 0; l_iHero < 6; l_iHero++) CHECK(f_PickDanger(l_oR, "line", l_iHero, 0.9f) & (1u << l_iHero), "a line is aimed at the hero's column");
        CHECK(f_PickDanger(l_oR, "fan", 4, 0.0f) == 0b101111u, "a half circle: only the middle of the far row is clear");
        CHECK(f_PickDanger(l_oR, "nothing", 0, 0.0f) == 0u, "an unknown shape: none");
        {   // any grid: the shapes as forms, not cell numbers
            const sCellRules l_oG = f_CellRulesFromJson(nlohmann::json::parse(R"({ "cells": { "cols": 3, "rows": 5,
              "shapes": { "top": [{ "row": 0 }], "bottom": [{ "row": -1 }], "line": [{ "cols": "each" }], "band": [{ "rows": "each" }],
                          "edge": [{ "col": -1 }], "fan": [{ "allBut": "start" }], "off": [[0, 99]] } } })"));
            CHECK(l_oG.m_iCols == 3 && l_oG.m_iRows == 5 && f_CellStart(l_oG, 3, 5) == 13 && f_CellStart(l_oG, 2, 2) == 3, "the start: the far row's middle");
            CHECK(f_PickDanger(l_oG, "top", 13, 0.0f) == 0b111u && f_PickDanger(l_oG, "bottom", 0, 0.0f) == (0b111u << 12), "rows, counted from either end");
            CHECK(f_PickDanger(l_oG, "line", 13, 0.0f) == ((1u << 1) | (1u << 4) | (1u << 7) | (1u << 10) | (1u << 13)), "a column aimed at the hero");
            CHECK(f_PickDanger(l_oG, "band", 7, 0.0f) == (0b111u << 6), "a row aimed at the hero");
            CHECK(f_PickDanger(l_oG, "edge", 0, 0.0f) == ((1u << 2) | (1u << 5) | (1u << 8) | (1u << 11) | (1u << 14)), "the last column");
            CHECK(f_PickDanger(l_oG, "fan", 0, 0.0f) == (0x7fffu & ~(1u << 13)), "everything but the start");
            CHECK(f_PickDanger(l_oG, "line", 3, 0.0f, 2, 2) == ((1u << 1) | (1u << 3)), "another grid: 2 x 2");
            CHECK(f_PickDanger(l_oG, "off", 0, 0.0f) == 1u, "a cell off the grid is dropped");
            CHECK(f_CellStep(13, 0, -1, 3, 5) == 10 && f_CellStep(14, 1, 0, 3, 5) == 14 && f_CellStep(1, 0, -1, 3, 5) == 1 && f_CellStep(3, 0, 1, 2, 2) == 3, "steps on any grid");
            const sCellRules l_oBig = f_CellRulesFromJson(nlohmann::json::parse(R"({ "cells": { "cols": 8, "rows": 8 } })"));
            CHECK(l_oBig.m_iCols * l_oBig.m_iRows <= g_iCellMaxCount, "the grid fits the 32-bit mask");
        }
        CHECK(f_CellStep(4, 0, -1) == 1 && f_CellStep(0, -1, 0) == 0 && f_CellStep(2, 1, 0) == 2 && f_CellStep(3, 0, 1) == 3 && f_CellStep(4, 1, 0) == 5, "steps, stopped at the edges");
    }
    CHECK(f_PlayTypeFromString("swipeGesture") == ePlayType::eSWIPE_GESTURE && f_PlayTypeFromString("freeShot") == ePlayType::eFREE_SHOT &&
              std::string(f_PlayTypeName(ePlayType::eSEQUENCE_CLICK)) == "sequenceClick" && f_IsSwipePlay(ePlayType::eSWIPE_GESTURE) && f_IsFreePlay(ePlayType::eFREE_TAP) && !f_IsFreePlay(ePlayType::eMASH), "the types");
    {   // a free mode as data, and the older kind names
        const sSpecialMoveTable l_oT = f_SpecialMovesFromJson(nlohmann::json::parse(R"({
          "free": { "use": "ultimate", "damage": 0, "play": { "kind": "freeSwipe", "timeMs": 3000, "hitDamage": 0.5 } },
          "old": { "play": { "kind": "slice", "cues": ["way", "v"] } },
          "star": { "play": { "kind": "shape", "shape": "pentagram" } }
        })"));
        const sSpecialMove* l_pF = l_oT.f_Find("free");
        CHECK(l_pF && l_pF->m_oPlay.m_eType == ePlayType::eFREE_SWIPE && l_pF->m_oPlay.m_fHitDamage == 0.5f && l_pF->m_oPlay.m_iTimeMs == 3000, "a free mode");
        CHECK(l_oT.f_Find("old")->m_oPlay.m_eType == ePlayType::eSWIPE_WAY && l_oT.f_Find("old")->m_oPlay.m_iPoints == 2, "an older kind name still reads");
        CHECK(l_oT.f_Find("star")->m_oPlay.m_eType == ePlayType::eDRAW_SHAPE && l_oT.f_Find("star")->m_oPlay.m_iPoints == 5, "and a shape's steps");
    }
    CHECK(f_PlayTypeFromString("swipeGesture") == ePlayType::eSWIPE_GESTURE && f_PlayTypeFromString("freeShot") == ePlayType::eFREE_SHOT, "names");
    CHECK(f_PlayTypeFromString("pullRelease") == ePlayType::ePULL_RELEASE && f_PlayTypeFromString("bow") == ePlayType::ePULL_RELEASE, "the new name and the older one");
    CHECK(std::string(f_PlayTypeName(ePlayType::eSEQUENCE_CLICK)) == "sequenceClick" && f_PlayTypeFromString("anything") == ePlayType::eTRACK, "names back");
    CHECK(f_IsSwipePlay(ePlayType::eSWIPE_GESTURE) && f_IsFreePlay(ePlayType::eFREE_TAP) && !f_IsFreePlay(ePlayType::eMASH), "the groups");
    // ---- the memory blade and the chain (docs/gameplay/22 §2, §3) ----
    CHECK(f_PlayTypeFromString("swipeRecall") == ePlayType::eSWIPE_RECALL && f_PlayTypeFromString("swipeChain") == ePlayType::eSWIPE_CHAIN &&
              std::string(f_PlayTypeName(ePlayType::eSWIPE_RECALL)) == "swipeRecall" && std::string(f_PlayTypeName(ePlayType::eSWIPE_CHAIN)) == "swipeChain" &&
              f_IsSwipePlay(ePlayType::eSWIPE_RECALL) && f_IsSwipePlay(ePlayType::eSWIPE_CHAIN) && !f_IsCueTrackSwipe(ePlayType::eSWIPE_RECALL) &&
              f_IsCueTrackSwipe(ePlayType::eSWIPE_WAY), "recall and chain: names, in the swipe family, off the cue track");
    {   // recall: shown one by one (500 ms each, 80 ms apart), "Go!" 250 ms, then all answered from memory in 1 s
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eSWIPE_RECALL, 3, false, l_v4Area, 21);
        CHECK(l_oP.f_Started() && l_oP.f_RecallPhase() == cTouchPlay::eRecallPhase::Show && l_oP.f_RecallShowing() == 0, "starts showing the first");
        CHECK(l_oP.f_CueDir(0) != l_oP.f_CueDir(1) && l_oP.f_CueDir(1) != l_oP.f_CueDir(2), "never the same way twice in a row");
        f_Swipe(l_oP, 650, 200, l_oP.f_CueDir(0) * 45.0f, 160);
        CHECK(l_oP.f_Index() == 0 && l_oP.f_TakeHits().empty(), "a swipe while showing: nothing");
        l_oP.f_Update(530);
        CHECK(l_oP.f_RecallShowing() == -1, "a blank between two");
        l_oP.f_Update(70);
        CHECK(l_oP.f_RecallShowing() == 1 && l_oP.f_RecallShownAgeMs() == 20, "then the second");
        CHECK(l_oP.f_TimeLeft() == 1.0f, "no clock while showing");
        l_oP.f_Update(1200);   // 1800: all three shown (3 x 580)
        CHECK(l_oP.f_RecallPhase() == cTouchPlay::eRecallPhase::Ready && l_oP.f_RecallShowing() == -1, "then Go!");
        l_oP.f_Update(250);
        CHECK(l_oP.f_RecallPhase() == cTouchPlay::eRecallPhase::Answer && l_oP.f_AnswerTimeMs() == 1000, "then the answers, 1 s");
        f_Swipe(l_oP, 650, 200, l_oP.f_CueDir(0) * 45.0f, 160);
        auto l_vH = l_oP.f_TakeHits();
        CHECK(l_oP.f_Index() == 1 && l_vH.size() == 1 && l_vH[0].m_bOk, "the first from memory: a hit at once");
        f_Swipe(l_oP, 650, 200, l_oP.f_CueDir(1) * 45.0f + 180.0f, 160);
        l_vH = l_oP.f_TakeHits();
        CHECK(l_oP.f_Index() == 2 && l_vH.size() == 1 && !l_vH[0].m_bOk, "the wrong way: that one missed, the next is due");
        l_oP.f_Update(1000);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_iHits == 1 && l_oP.f_Result().m_iPoints == 3 && l_oP.f_TakeHits().size() == 1, "time up: the rest missed");
    }
    {   // a red prompt: swipe the other way; the answer time grows per prompt
        sTouchPlaySettings l_oS;
        l_oS.m_fRecallReverse = 1.0f;
        l_oS.m_iRecallPerCueMs = 200;
        l_oS.m_iRecallShowMs = 300; l_oS.m_iRecallGapMs = 0; l_oS.m_iRecallReadyMs = 0;
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eSWIPE_RECALL, 2, false, l_v4Area, 5, l_oS);
        CHECK(l_oP.f_CueReversed(0) && l_oP.f_CueReversed(1) && l_oP.f_AnswerTimeMs() == 1400, "all red; 1 s + 2 x 0.2 s");
        l_oP.f_Update(600);
        CHECK(l_oP.f_RecallPhase() == cTouchPlay::eRecallPhase::Answer, "no Go! when it is 0");
        f_Swipe(l_oP, 650, 200, l_oP.f_CueDir(0) * 45.0f, 160);
        f_Swipe(l_oP, 650, 200, l_oP.f_CueDir(1) * 45.0f + 180.0f, 160);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_iHits == 1, "the arrow's own way misses a red one; the other way cuts it");
    }
    {   // chain: every command due in order at once, one clock for all
        sTouchPlaySettings l_oS;
        l_oS.m_vSliceCues = {"way", "v", "way"};
        l_oS.m_iChainTimeMs = 2000;
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eSWIPE_CHAIN, 3, true, l_v4Area, 8, l_oS);
        CHECK(l_oP.f_Started() && l_oP.f_RecallPhase() == cTouchPlay::eRecallPhase::Answer && l_oP.f_CueKind(1) == "v", "answers at once; the second a V");
        f_Swipe(l_oP, 650, 200, l_oP.f_CueDir(0) * 45.0f, 160);
        l_oP.f_Update(500);
        CHECK(l_oP.f_Index() == 1 && std::fabs(l_oP.f_TimeLeft() - 0.75f) < 0.01f, "one done; a quarter of the time gone");
        f_Swipe(l_oP, 650, 200, 0.0f, 160);   // a straight line is not a V
        CHECK(l_oP.f_Index() == 2 && l_oP.f_Result().m_iHits == 1, "a wrong one: missed, the next is due");
        CHECK(l_oP.f_CueKind(2) == "way", "the third is a way");
        f_Swipe(l_oP, 650, 200, l_oP.f_CueDir(2) * 45.0f, 160);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_iHits == 2 && !l_oP.f_Result().m_bFailed, "2 of 3");
        cTouchPlay l_oLate;
        l_oLate.f_Start(ePlayType::eSWIPE_CHAIN, 3, true, l_v4Area, 8, l_oS);
        l_oLate.f_Update(2000);
        CHECK(l_oLate.f_Done() && l_oLate.f_Result().m_bFailed && l_oLate.f_TakeHits().size() == 3, "time up with none done: all missed");
    }
    {   // the weapon's recall rows by level, and the battle.json defaults
        const sWeaponPlay l_oW = f_WeaponPlayFromJson("m", nlohmann::json::parse(R"({ "recall": [
            { "lv": 1, "showMs": 500, "answerMs": 1000 }, { "lv": 6, "reverse": 0.2 }, { "lv": 3, "answerMs": 1300 } ] })"));
        const sWeaponPlay::sRecall l_oR1 = l_oW.f_RecallAt(1), l_oR4 = l_oW.f_RecallAt(4), l_oR9 = l_oW.f_RecallAt(9);
        CHECK(l_oR1.m_iAnswerMs == 1000 && l_oR1.m_fReverse < 0.0f && l_oR1.m_iPerCueMs < 0, "Lv 1: its own keys; the rest unset");
        CHECK(l_oR4.m_iAnswerMs == 1300 && l_oR4.m_iShowMs == 500, "Lv 4: Lv 3's answer time, Lv 1's show time");
        CHECK(l_oR9.m_fReverse == 0.2f && l_oR9.m_iAnswerMs == 1300, "Lv 9: red prompts too");
        const sTouchPlaySettings l_oS = f_TouchPlayFromJson(nlohmann::json::parse(R"({ "plays": { "recallAnswerMs": 1200, "recallReverse": 3, "chainTimeMs": 4000 } })"));
        CHECK(l_oS.m_iRecallAnswerMs == 1200 && l_oS.m_fRecallReverse == 1.0f && l_oS.m_iChainTimeMs == 4000 && l_oS.m_iRecallShowMs == 500, "battle.json plays: read and kept in range");
    }
    {   // a chain move: its points from its cues, minHits, and a finish for the full play or the partial one
        const sSpecialMoveTable l_oT = f_SpecialMovesFromJson(nlohmann::json::parse(R"({
          "chain": { "play": { "kind": "swipeChain", "timeMs": 5000, "minHits": 6, "cues": ["way","way","way","way","way","way","way","way","way","way"] },
                     "finish": [ { "at": 0, "do": "camera", "ms": 2000, "when": "full" }, { "at": 0, "do": "banner", "ms": 900, "when": "partial" },
                                 { "at": 100, "do": "shake", "ms": 300 } ] } })"));
        const sSpecialMove* l_pC = l_oT.f_Find("chain");
        CHECK(l_pC && l_pC->m_oPlay.m_eType == ePlayType::eSWIPE_CHAIN && l_pC->m_oPlay.m_iPoints == 10 && l_pC->m_oPlay.m_iMinHits == 6, "ten commands, at least six");
        CHECK(l_pC && f_BeatOn(l_pC->m_vFinish[0], true) && !f_BeatOn(l_pC->m_vFinish[0], false) && f_BeatOn(l_pC->m_vFinish[1], false) &&
                  f_BeatOn(l_pC->m_vFinish[2], true) && f_BeatOn(l_pC->m_vFinish[2], false), "full / partial / always");
        CHECK(l_pC && f_ShowLength(l_pC->m_vFinish, true) == 2000 && f_ShowLength(l_pC->m_vFinish, false) == 900, "each outcome's show length");
        CHECK(l_pC && !f_BeatOn(l_pC->m_vFinish[1], false, false) && f_BeatOn(l_pC->m_vFinish[2], false, false) && f_ShowLength(l_pC->m_vFinish, false, false) == 400,
              "a fizzle: no partial beats, only those for always");
        sShowBeat l_oLanded;
        l_oLanded.m_strWhen = "landed";
        CHECK(f_BeatOn(l_oLanded, true, true) && f_BeatOn(l_oLanded, false, true) && !f_BeatOn(l_oLanded, false, false), "\"landed\": full or partial, not a fizzle");
    }
    // ---- the bow's volley: circles round a ring (docs/gameplay/22 §4) ----
    {
        CHECK(f_PlayTypeFromString("spinCircle") == ePlayType::eSPIN_CIRCLE && std::string(f_PlayTypeName(ePlayType::eSPIN_CIRCLE)) == "spinCircle" &&
                  !f_IsSwipePlay(ePlayType::eSPIN_CIRCLE), "spinCircle: its name both ways, not a swipe");
        sTouchPlaySettings l_oS;
        l_oS.m_vSliceCues = {"cw", "ccw"};
        l_oS.m_iSpinTimeMs = 3000;
        const glm::vec4 l_v4Ring(400, 100, 200, 200);   // the ring's middle at (500, 200)
        // round the middle, `turns` times (< 0: anticlockwise), radius 80, a point every 10 degrees, held
        auto l_fnCircle = [](cTouchPlay& l_oP, float l_fTurns) {
            const int l_iSteps = (int)std::lround(std::fabs(l_fTurns) * 36.0f);
            for (int l_iK = 0; l_iK <= l_iSteps; l_iK++) {
                const float l_fA = (l_fTurns > 0 ? 1.0f : -1.0f) * (float)l_iK * 10.0f / 57.29578f;
                l_oP.f_Pointer(l_iK == 0 ? 0 : 1, 500.0f + 80.0f * std::cos(l_fA), 200.0f + 80.0f * std::sin(l_fA));
            }
            l_oP.f_Pointer(2, 500.0f + 80.0f * std::cos((l_fTurns > 0 ? 1.0f : -1.0f) * (float)l_iSteps * 10.0f / 57.29578f), 200.0f);
        };
        cTouchPlay l_oP;
        l_oP.f_Start(ePlayType::eSPIN_CIRCLE, 2, true, l_v4Ring, 3, l_oS);
        CHECK(l_oP.f_Started() && l_oP.f_SpinClockwise(0) && !l_oP.f_SpinClockwise(1) && glm::length(l_oP.f_SpinCentre() - glm::vec2(500, 200)) < 0.01f,
              "starts at once; clockwise then anticlockwise; the ring in the area's middle");
        l_fnCircle(l_oP, -1.0f);
        CHECK(l_oP.f_Index() == 0 && l_oP.f_SpinProgress() == 0.0f, "the wrong way does nothing");
        l_fnCircle(l_oP, 0.5f);
        CHECK(l_oP.f_Index() == 0 && l_oP.f_SpinProgress() > 0.4f && l_oP.f_SpinProgress() < 0.7f, "half a turn: half done");
        l_fnCircle(l_oP, 0.5f);
        CHECK(l_oP.f_Index() == 1 && l_oP.f_Result().m_iHits == 1, "the other half, in a second stroke: one circle");
        l_fnCircle(l_oP, 1.0f);
        CHECK(l_oP.f_Index() == 1, "clockwise again: the next is anticlockwise");
        l_fnCircle(l_oP, -1.0f);
        CHECK(l_oP.f_Done() && l_oP.f_Result().m_iHits == 2 && !l_oP.f_Result().m_bFailed, "2 of 2");
        cTouchPlay l_oNear;   // round the middle itself: not read
        l_oNear.f_Start(ePlayType::eSPIN_CIRCLE, 2, true, l_v4Ring, 3, l_oS);
        for (int l_iK = 0; l_iK <= 72; l_iK++) l_oNear.f_Pointer(l_iK == 0 ? 0 : 1, 500.0f + 10.0f * std::cos(l_iK * 0.1745f), 200.0f + 10.0f * std::sin(l_iK * 0.1745f));
        CHECK(l_oNear.f_Index() == 0, "tiny circles round the middle do not count");
        l_oNear.f_Update(3000);
        CHECK(l_oNear.f_Done() && l_oNear.f_Result().m_iHits == 0 && l_oNear.f_TakeHits().size() == 2, "time up: the turns not done are missed");
        cTouchPlay l_oHalf;   // no cues: half one way, half the other
        l_oHalf.f_Start(ePlayType::eSPIN_CIRCLE, 6, true, l_v4Ring, 3, sTouchPlaySettings());
        CHECK(l_oHalf.f_SpinClockwise(2) && !l_oHalf.f_SpinClockwise(3), "6 with no cues: 3 clockwise, 3 anticlockwise");
        const sTouchPlaySettings l_oJ = f_TouchPlayFromJson(nlohmann::json::parse(R"({ "plays": { "spinTimeMs": 5000, "spinTurnDeg": 10 } })"));
        CHECK(l_oJ.m_iSpinTimeMs == 5000 && l_oJ.m_fSpinTurnDeg == 90.0f, "battle.json spin: read and kept in range");
        const sSpecialMoveTable l_oT = f_SpecialMovesFromJson(nlohmann::json::parse(R"({
          "volley": { "play": { "kind": "spinCircle", "size": 220, "minHits": 3, "guideFx": "spin_spark", "cues": ["cw","cw","cw","ccw","ccw","ccw"] },
                      "finish": [ { "at": 800, "do": "hits", "count": 10, "gapMs": 150, "clip": "attack", "speed": 4 } ] } })"));
        const sSpecialMove* l_pV = l_oT.f_Find("volley");
        CHECK(l_pV && l_pV->m_oPlay.m_eType == ePlayType::eSPIN_CIRCLE && l_pV->m_oPlay.m_iPoints == 6 && l_pV->m_oPlay.m_strGuideFx == "spin_spark" &&
                  l_pV->m_vFinish[0].m_fSpeed == 4.0f && l_pV->m_vFinish[0].m_strClip == "attack", "a volley move: 6 turns from its cues, its guide, its fast shots");
    }
    if (g_iFail) { std::printf("play_types_test: %d failure(s)\n", g_iFail); return 1; }
    std::printf("play_types_test: all passed\n");
    return 0;
}
