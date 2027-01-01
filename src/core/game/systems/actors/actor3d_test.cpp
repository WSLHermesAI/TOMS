// actor3d_test.cpp -- the 3D fighters without the game (docs/engine/29_3D_HERO.md §4): the shipped actors3d.json and its models
// (every clip, bone and place it names is there; no model carries an animation or somebody else's part), an actor playing (the
// arrow on the string, away and landing with the blow; the step to the target), a change saved, and where an effect is drawn.
// No renderer. Exits 0 on success. Run in assets/.
#include "actor3d.h"
#include "actor_book.h"
#include "actor_cast.h"
#include "actor_models.h"
#include "fx_place.h"
#include "game_names.h"
#include "gltf_model.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cstdio>
#include <fstream>
#include <memory>
#include <set>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

using toms::cActor3D;
using toms::cActorBook;
using toms::sActorDef;

namespace {

void f_TestBook(const nlohmann::json& l_jFile, cActorBook& l_oBook) {
    std::string l_strError;
    CHECK(l_oBook.f_Load(l_jFile, &l_strError), "actors3d.json loads: " + l_strError);
    for (const auto& [l_strWeapon, l_jW] : l_jFile["hero"].items())   // name-ok: the file's own words
        for (bool l_bWalk : {false, true}) CHECK(l_oBook.f_Find(l_oBook.f_Hero(l_strWeapon, l_bWalk)), "the hero's actor with " + l_strWeapon);
    for (const auto& [l_strId, l_jM] : l_jFile["monsters"].items()) CHECK(l_oBook.f_Find(l_oBook.f_Monster(l_strId)), "the actor of " + l_strId);   // name-ok
    for (const char* l_pszWeapon : {"sword", "bow", "wand", "qingxiao_blade", "war_hammer", "twin_daggers", ""})   // name-ok
        for (bool l_bWalk : {false, true}) {   // Leo at 22, ten years later (docs/gameplay/49 Q318)
            const std::string l_strBoy = l_oBook.f_Hero(l_pszWeapon, l_bWalk), l_strMan = l_oBook.f_Hero(l_pszWeapon, l_bWalk, "later");   // name-ok
            CHECK(l_strMan != l_strBoy && l_oBook.f_Find(l_strMan) && l_oBook.f_Hero(l_pszWeapon, l_bWalk, "orphan") == l_strBoy, "his own figure ten years later, the boy's in every other story");   // name-ok
        }
    CHECK(l_oBook.f_Hero("no such weapon", false).empty() && l_oBook.f_Monster("nobody").empty(), "one without an actor: none");   // name-ok
    CHECK(!l_oBook.f_Hero("", false).empty() && l_oBook.f_Hero("", false) == l_oBook.f_Hero("unarmed", false), "bare hands have a figure");   // name-ok

    // saved and read again: the same; a change is written into its own actor only, what it takes from its base is not
    CHECK(nlohmann::json::parse(l_oBook.f_Text()) == l_jFile, "the text to save is the same data");
    cActorBook l_oEdit;
    l_oEdit.f_Load(l_jFile);
    sActorDef l_oBow = *l_oEdit.f_Find("hero_bow");   // name-ok
    l_oBow.m_oShot.m_iFlightMs = 333;
    l_oEdit.f_Set(l_oBow);
    const nlohmann::json& l_jBow = l_oEdit.f_Json()["actors"]["hero_bow"];   // name-ok
    CHECK(l_jBow["shot"]["flightMs"] == 333 && !l_jBow.contains("model") && !l_jBow.contains("aliases"), "only what differs from the base is written");   // name-ok
    CHECK(l_oEdit.f_Find("hero_bow_walk")->m_oShot.m_iFlightMs == 333, "the actors made from it change with it");   // name-ok
    CHECK(l_oEdit.f_Json()["actors"]["hero_sword"] == l_jFile["actors"]["hero_sword"], "the others stay");   // name-ok
    cActorBook l_oBad;
    CHECK(!l_oBad.f_Load({{"actors", {{"x", {{"blendMs", "soon"}}}}}}, &l_strError) && l_oBad.f_Names().empty(), "a wrong value is refused");   // name-ok
}

// The owner, 2026-12-23: a model, its clips, a weapon and the arrow are separate files
void f_TestFiles(const cActorBook& l_oBook, toms::cActorModels& l_oModels) {
    std::set<std::string> l_setModels, l_setClips;
    for (const std::string& l_strName : l_oBook.f_Names()) {
        const sActorDef& l_oD = *l_oBook.f_Find(l_strName);
        l_setModels.insert({l_oD.m_strModel, l_oD.m_oShot.m_strModel});
        l_setClips.insert({l_oD.m_strClips, l_oD.m_strMoreClips});
        for (const toms::sActorAttach& l_oT : l_oD.m_vAttach) { l_setModels.insert(l_oT.m_strModel); l_setClips.insert(l_oT.m_strClips); }
    }
    for (const std::string& l_strF : l_setModels) {
        if (l_strF.empty()) continue;
        const auto l_spM = l_oModels.f_Get(l_strF);
        CHECK(l_spM && l_spM->f_VertexCount() > 0 && l_spM->m_vAnimations.empty(), l_strF + ": a model, with no animation in it");
    }
    for (const std::string& l_strF : l_setClips) {
        if (l_strF.empty()) continue;
        const auto l_spM = l_oModels.f_Get(l_strF);
        CHECK(l_spM && l_spM->f_VertexCount() == 0 && !l_spM->m_vAnimations.empty(), l_strF + ": animations, with no model in them");
        for (const std::string& l_strName : l_oBook.f_Names()) {
            const sActorDef& l_oD = *l_oBook.f_Find(l_strName);
            if ((l_oD.m_strClips != l_strF && l_oD.m_strMoreClips != l_strF) || !l_spM || !l_oModels.f_Get(l_oD.m_strModel)) continue;
            std::vector<std::string> l_vMissing;
            CHECK(!toms::gltf::f_ClipsFor(*l_spM, *l_oModels.f_Get(l_oD.m_strModel), &l_vMissing).empty() && l_vMissing.empty(), l_strName + ": its model has every bone its clips move");
        }
    }
}

// Every clip, place and time an actor's data names
void f_TestNames(const cActorBook& l_oBook, toms::cActorModels& l_oModels) {
    for (const std::string& l_strName : l_oBook.f_Names()) {
        const sActorDef& l_oD = *l_oBook.f_Find(l_strName);
        if (l_oD.m_strClips.empty()) continue;   // (one others are made from)
        std::unique_ptr<cActor3D> l_upA = cActor3D::f_Make(l_oD, l_oModels);
        CHECK(l_upA, l_strName + " is made");
        if (!l_upA) continue;
        l_upA->f_Stand(glm::vec3(0.0f), 0.0f, 1.7f);
        glm::vec3 l_v3P(0.0f);
        CHECK(l_upA->f_Point(l_oD.m_strFxAt, glm::vec3(0.0f), l_v3P), l_strName + ": fxAt " + l_oD.m_strFxAt);
        for (const std::string& l_strC : l_oD.m_vLoops) CHECK(l_upA->f_Has(l_strC), l_strName + ": loops " + l_strC);
        for (const auto& l_pairA : l_oD.m_mapAliases) CHECK(l_upA->f_Has(l_pairA.second), l_strName + ": alias to " + l_pairA.second);
        for (const auto& l_pairH : l_oD.m_mapHitMs) CHECK(l_pairH.second < l_upA->f_LengthMs(l_pairH.first), l_strName + ": the blow of " + l_pairH.first + " is within it");
        for (const auto& l_pairS : l_oD.m_mapStepM) CHECK(l_oD.f_HitMs(l_pairS.first) >= 0, l_strName + ": it steps in " + l_pairS.first + ", which has a blow");
        for (const auto& l_pairE : l_oD.m_mapEvents)
            for (const toms::sActorEvent& l_oE : l_pairE.second) {
                CHECK(l_oE.m_iMs <= l_upA->f_LengthMs(l_pairE.first), l_strName + ": an event past the end of " + l_pairE.first);
                CHECK(l_oE.m_strOn.empty() || l_upA->f_Point(l_oE.m_strOn, l_oE.m_v3At, l_v3P), l_strName + ": no place " + l_oE.m_strOn);
            }
        if (!l_oD.m_oShot.m_strModel.empty())
            CHECK(l_upA->f_Point(l_oD.m_oShot.m_strOn, l_oD.m_oShot.m_v3At, l_v3P) && l_upA->f_Point(l_oD.m_oShot.m_strToward, glm::vec3(0.0f), l_v3P), l_strName + ": the arrow's places");
    }
}

void f_TestShot(const cActorBook& l_oBook, toms::cActorModels& l_oModels) {
    sActorDef l_oD = *l_oBook.f_Find("hero_bow");   // name-ok
    l_oD.m_oShot.m_strHitFx = "landed";            // name-ok: this test's own effect
    std::unique_ptr<cActor3D> l_upA = cActor3D::f_Make(l_oD, l_oModels);
    if (!l_upA) return;
    const glm::vec3 l_v3Target(0.0f, 1.0f, 6.0f);
    int l_iMs = 0, l_iLanded = -1, l_iAway = -1;
    glm::vec3 l_v3Landed(0.0f);
    l_upA->f_SetOnEvent([&](const toms::sActorCue& l_oC) { if (l_oC.m_bOnTarget) { l_iLanded = l_iMs; l_v3Landed = l_oC.m_v3At; } });
    l_upA->f_Stand(glm::vec3(0.0f), 0.0f, 1.7f);
    l_upA->f_SetTarget(l_v3Target);
    CHECK(l_upA->f_Play(toms::state::g_pszAttack, true) && l_upA->f_ShotReady() && l_upA->f_ShotsFlying() == 0, "the arrow is on the string");
    for (l_iMs = 5; l_iMs < 600; l_iMs += 5) {
        l_upA->f_Update(5.0f);
        if (l_iAway < 0 && l_upA->f_ShotsFlying() == 1) { l_iAway = l_iMs; CHECK(!l_upA->f_ShotReady(), "away: none on the string"); }
    }
    const int l_iBlow = l_upA->f_BlowMs(toms::state::g_pszAttack);
    CHECK(l_iAway == 100, "the arrow goes at its time: " + std::to_string(l_iAway));
    CHECK(std::abs(l_iLanded - l_iBlow) <= 5, "it lands with the blow: " + std::to_string(l_iLanded) + " / " + std::to_string(l_iBlow));
    CHECK(glm::length(l_v3Landed - l_v3Target) < 1e-4f && l_upA->f_ShotsFlying() == 0, "on the target, and is gone");
    // the game hurries the clip: the arrow leaves soon after the player lets go, and lands when it was said to (every frame length)
    for (float l_fStep : {4.0f, 16.0f, 33.0f}) for (const char* l_pszClip : {toms::state::g_pszAttack, toms::state::g_pszAttackBig}) {
        l_iLanded = -1;
        l_upA->f_Play(l_pszClip, true);
        const int l_iIn = l_upA->f_HurryToBlow(450, 50);
        CHECK(l_upA->f_ShotReady() && l_iIn >= 50 + l_oD.m_oShot.m_iFlightMs && l_iIn <= 50 + l_oD.m_oShot.m_iFlightMostMs, "said to land in " + std::to_string(l_iIn));
        int l_iWant = -1;
        for (int l_iN = 1; l_iN * l_fStep < 700.0f; l_iN++) {
            l_iMs = l_iN;
            l_upA->f_Update(l_fStep);
            if (l_iWant < 0 && l_iN * l_fStep >= (float)l_iIn) l_iWant = l_iN;
        }
        CHECK(l_iLanded == l_iWant, std::string(l_pszClip) + ": in the frame it was said to land: " + std::to_string(l_iLanded) + " / " + std::to_string(l_iWant));
    }
    l_iLanded = -1;   // a miss flies past: it never lands
    l_upA->f_MissNext(true);
    l_upA->f_Play(toms::state::g_pszAttack, true);
    for (l_iMs = 5; l_iMs < 1200; l_iMs += 5) l_upA->f_Update(5.0f);
    CHECK(l_iLanded == -1 && l_upA->f_ShotsFlying() == 0, "a miss does not land");
    l_upA->f_MissNext(false);
    // a moment looked at in the editor: the arrow as it is then
    l_upA->f_Seek(50.0f);
    CHECK(l_upA->f_ShotReady(), "at 50 ms it is on the string");
    l_upA->f_Seek(150.0f);
    CHECK(!l_upA->f_ShotReady() && l_upA->f_ShotsFlying() == 0, "at 150 ms it is not");
    // the owner, 2026-12-24: the string is on his side of the bow, so the arrow points at the enemy; the pull plays once and holds
    for (const char* l_pszClip : {toms::state::g_pszIdle, toms::state::g_pszCharge}) {
        CHECK(l_upA->f_Play(l_pszClip, true), std::string("no clip ") + l_pszClip);
        for (int l_iT = 0; l_iT < 5000; l_iT += 10) l_upA->f_Update(10.0f);
        glm::vec3 l_v3String(0.0f), l_v3Bow(0.0f);
        l_upA->f_Point(l_oD.m_oShot.m_strOn, glm::vec3(0.0f), l_v3String);
        l_upA->f_Point(l_oD.m_oShot.m_strToward, glm::vec3(0.0f), l_v3Bow);
        CHECK(l_v3Bow.z > l_v3String.z + 0.02f, std::string(l_pszClip) + ": the bow is in front of its string (" + std::to_string(l_v3Bow.z - l_v3String.z) + " m)");
    }
    CHECK(l_upA->f_Finished() && l_upA->f_ShotReady(), "5 s after the pull began it is still held, the arrow on the string");
}

void f_TestStep(const cActorBook& l_oBook, toms::cActorModels& l_oModels) {
    const sActorDef& l_oD = *l_oBook.f_Find("hero_sword");   // name-ok
    std::unique_ptr<cActor3D> l_upA = cActor3D::f_Make(l_oD, l_oModels);
    if (!l_upA) return;
    l_upA->f_Stand(glm::vec3(0.0f), 0.0f, 1.7f);
    glm::vec3 l_v3Before(0.0f), l_v3Blow(0.0f), l_v3After(0.0f);
    l_upA->f_Play(toms::state::g_pszIdle, true);
    l_upA->f_Point("hand_r", glm::vec3(0.0f), l_v3Before);   // name-ok
    l_upA->f_Play(toms::state::g_pszAttack, true);
    const int l_iBlow = l_oD.f_HitMs(toms::state::g_pszAttack);
    for (int l_iMs = 0; l_iMs < l_iBlow; l_iMs += 10) l_upA->f_Update(10.0f);
    l_upA->f_Point("hand_r", glm::vec3(0.0f), l_v3Blow);   // name-ok
    CHECK(l_v3Blow.z > l_v3Before.z + 0.8f, "at the blow the sword's hand is at the target (forward " + std::to_string(l_v3Blow.z - l_v3Before.z) + " m)");
    for (int l_iMs = 0; l_iMs < 2000; l_iMs += 10) l_upA->f_Update(10.0f);
    CHECK(l_upA->f_Finished() && l_upA->f_StepM() == 0.0f, "back in his place");
    l_upA->f_Play(toms::state::g_pszAttack, true);
    CHECK(l_upA->f_HurryToBlow(100, 50) == 100 && l_upA->f_TimeMs() == (float)(l_iBlow - 100), "a cut touches 100 ms after the swipe");
    // hit: pushed at once, back in its place after
    l_upA->f_Play(toms::state::g_pszIdle, true);
    for (int l_iMs = 0; l_iMs < 2000; l_iMs += 10) l_upA->f_Update(10.0f);
    auto l_fnHead = [&] { l_upA->f_Stand(glm::vec3(0.0f), 0.0f, 1.7f); glm::vec3 l_v3P(0.0f); l_upA->f_Point("weapon", glm::vec3(0.0f), l_v3P); return l_v3P; };   // name-ok
    const glm::vec3 l_v3Still = l_fnHead();
    l_upA->f_Knock(glm::vec3(0.0f, 0.0f, -0.4f), 15.0f, 300.0f);
    CHECK(l_fnHead().z < l_v3Still.z - 0.2f, "knocked back in the hit's own frame");
    for (int l_iMs = 0; l_iMs < 300; l_iMs += 10) l_upA->f_Update(10.0f);
    const glm::vec3 l_v3Again = l_fnHead();
    l_upA->f_Knock(glm::vec3(0.0f), 0.0f, 0.0f);
    CHECK(glm::length(l_fnHead() - l_v3Again) < 1e-4f, "and in its place again");
    // the weapon stays in the hand, whatever he does
    glm::vec3 l_v3Grip(0.0f);
    l_upA->f_Point("weapon", -l_oD.m_vAttach[0].m_v3At, l_v3Grip);   // name-ok
    l_upA->f_Point("hand_r", glm::vec3(0.0f), l_v3After);            // name-ok
    CHECK(glm::length(l_v3Grip - l_v3After) < 0.02f, "the grip is in the hand");
}

// An effect is seen where its place is, and as big, though it is drawn nearer the camera
void f_TestFxPlace() {
    const glm::mat4 l_mat4View = glm::lookAt(glm::vec3(1.0f, 2.0f, 8.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 l_mat4Vp = glm::perspective(glm::radians(40.0f), 1.6f, 0.1f, 100.0f) * l_mat4View;
    toms::sFxPlace l_oP;
    l_oP.m_bWorld = true;
    l_oP.m_v3At = {0.7f, 1.2f, -1.0f};
    auto l_fnSeen = [&](const glm::vec4& l_v4At) { const glm::vec4 l_v4C = l_mat4Vp * l_v4At; return glm::vec3(l_v4C) / l_v4C.w; };
    const glm::mat4 l_mat4M = toms::f_FxPlaceMatrix(l_mat4Vp, l_oP);
    const glm::vec3 l_v3Real = l_fnSeen(glm::vec4(l_oP.m_v3At, 1.0f)), l_v3Drawn = l_fnSeen(l_mat4M * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
    CHECK(glm::length(glm::vec2(l_v3Real) - glm::vec2(l_v3Drawn)) < 1e-3f, "it is seen at its place");
    CHECK(l_v3Drawn.z < l_v3Real.z, "in front of what it is on");
    const float l_fUp = l_fnSeen(l_mat4M * glm::vec4(0.0f, -100.0f, 0.0f, 1.0f)).y - l_v3Drawn.y;   // 100 px up: 1 m
    const float l_fMetre = l_fnSeen(glm::vec4(l_oP.m_v3At + glm::vec3(0.0f, 1.0f, 0.0f), 1.0f)).y - l_v3Real.y;
    CHECK(l_fUp > 0.0f && std::fabs(l_fUp / l_fMetre - 1.0f) < 0.02f, "as big as there: " + std::to_string(l_fUp / l_fMetre));
}

}  // namespace

// The web (docs/engine/26): a file asked for before it was downloaded is read again once it is here
void f_TestLate() {
    bool l_bHere = false;
    toms::cActorModels l_oModels;
    l_oModels.f_SetResolve([&](const std::string& l_strP) { return (l_bHere ? "media/" : "not here yet/") + l_strP; });
    l_oModels.f_SetWait(true);
    const std::string l_strFile = "actors3d/arrow.glb";   // name-ok
    CHECK(!l_oModels.f_Get(l_strFile) && l_oModels.f_Failed(l_strFile), "a file that is not here");
    l_bHere = true;
    CHECK(!l_oModels.f_Get(l_strFile), "it is not read again every frame");
    l_oModels.f_RetryFailed();
    CHECK(l_oModels.f_Get(l_strFile) && !l_oModels.f_Failed(l_strFile), "read again after the files arrived");
}

// A fight's files read ahead: nothing is tried before it is here, then one a step
void f_TestAhead(const nlohmann::json& l_jFile) {
    bool l_bHere = false;
    int l_iAsked = 0;
    toms::cActorCast l_oCast;
    l_oCast.f_Load(l_jFile, [&](const std::string& l_strP) { l_iAsked++; return (l_bHere ? "media/" : "not here yet/") + l_strP; });
    l_oCast.f_SetAllowed(true);
    l_oCast.f_SetWait(true);
    const sActorDef* l_pDef = l_oCast.f_Monster("thicketoad");   // name-ok
    CHECK(l_pDef, "the Thicketoad has a 3D fighter");
    if (!l_pDef) return;
    l_oCast.f_Ahead(l_pDef);
    l_oCast.f_StepAhead();
    l_bHere = true;
    for (size_t l_nI = 0; l_nI < l_pDef->f_Files().size(); l_nI++) l_oCast.f_StepAhead();   // (one that had failed would need f_RetryFailed)
    l_iAsked = 0;
    CHECK(l_oCast.f_Ready(l_pDef) && l_iAsked == 0, "every file was read ahead");
    CHECK(!l_oCast.f_Coming(l_pDef), "and none is still coming");
}

// Walking and running at any speed, a foot that is flat on the ground stays where it is (tools/model3d/gait.py, "pace")
void f_TestPace(const cActorBook& l_oBook, toms::cActorModels& l_oModels) {
    struct sGait { const char* m_pszClip; float m_fFrom, m_fTo; };   // the part of the clip the right foot is flat
    for (const char* l_pszWho : {"hero_sword", "hero_staff", "hero_bow", "hero_bow_walk", "leo_bow", "folk"})   // name-ok
        for (const sGait& l_oG : {sGait{toms::state::g_pszWalk, 0.12f, 0.30f}, sGait{toms::state::g_pszRun, 0.07f, 0.14f}})
            for (float l_fRate : {0.7f, 1.0f, 1.4f}) {
                const sActorDef& l_oD = *l_oBook.f_Find(l_pszWho);
                const std::unique_ptr<cActor3D> l_upA = cActor3D::f_Make(l_oD, l_oModels);
                const auto l_itP = l_oD.m_mapPace.find(l_oG.m_pszClip);
                CHECK(l_upA && l_itP != l_oD.m_mapPace.end(), std::string(l_pszWho) + " has a pace for its " + l_oG.m_pszClip);
                if (!l_upA || l_itP == l_oD.m_mapPace.end()) return;
                l_upA->f_Stand(glm::vec3(0.0f), 0.0f, 1.6f);
                const float l_fSpeed = l_itP->second * l_upA->f_Height() * l_fRate;
                l_upA->f_Play(l_oG.m_pszClip, true);
                CHECK(l_upA->f_PaceTo(l_fSpeed, 0.1f, 3.0f), "it plays by its pace");
                float l_fLeast = 1e6f, l_fMost = -1e6f, l_fZ = 0.0f;
                const float l_fLong = (float)l_upA->f_LengthMs(l_oG.m_pszClip);
                while (l_upA->f_TimeMs() < l_fLong * l_oG.m_fTo) {
                    l_upA->f_Update(4.0f);
                    l_upA->f_Stand(glm::vec3(0.0f, 0.0f, l_fZ += l_fSpeed * 0.004f), 0.0f, 1.6f);
                    glm::vec3 l_v3Foot(0.0f);
                    CHECK(l_upA->f_Point("bone_26", glm::vec3(0.0f), l_v3Foot), "its right ankle");   // name-ok
                    if (l_upA->f_TimeMs() < l_fLong * l_oG.m_fFrom) continue;
                    l_fLeast = std::min(l_fLeast, l_v3Foot.z);
                    l_fMost = std::max(l_fMost, l_v3Foot.z);
                }
                CHECK(l_fMost - l_fLeast < 0.03f, std::string(l_pszWho) + " " + l_oG.m_pszClip + ": the foot slides " + std::to_string(l_fMost - l_fLeast) + " m");
            }
    // from the walk into the run with the same foot in front
    const std::unique_ptr<cActor3D> l_upA = cActor3D::f_Make(*l_oBook.f_Find("hero_bow"), l_oModels);   // name-ok
    l_upA->f_Play(toms::state::g_pszWalk, true);
    l_upA->f_Update((float)l_upA->f_LengthMs(toms::state::g_pszWalk) * 0.5f);
    l_upA->f_Play(toms::state::g_pszRun, false);
    CHECK(std::fabs(l_upA->f_TimeMs() / (float)l_upA->f_LengthMs(toms::state::g_pszRun) - 0.5f) < 0.02f, "the run goes on from the walk's step");
    l_upA->f_Play(toms::state::g_pszIdle, false);
    CHECK(l_upA->f_TimeMs() == 0.0f && !l_upA->f_PaceTo(1.0f, 0.5f, 2.0f), "standing starts at its beginning and has no pace");
}

int main() {
    nlohmann::json l_jFile;
    std::ifstream l_oIn("data/actors3d.json");   // name-ok: run in assets/
    CHECK(l_oIn.good(), "data/actors3d.json is there");
    if (l_oIn.good()) l_oIn >> l_jFile;
    toms::cActorModels l_oModels;
    l_oModels.f_SetResolve([](const std::string& l_strP) { return "media/" + l_strP; });
    l_oModels.f_SetWait(true);
    cActorBook l_oBook;
    if (!g_iFail) {
        f_TestBook(l_jFile, l_oBook);
        f_TestFiles(l_oBook, l_oModels);
        f_TestNames(l_oBook, l_oModels);
        f_TestShot(l_oBook, l_oModels);
        f_TestStep(l_oBook, l_oModels);
        f_TestPace(l_oBook, l_oModels);
    }
    f_TestLate();
    f_TestAhead(l_jFile);
    f_TestFxPlace();
    std::printf(g_iFail ? "actor3d_test: %d failed\n" : "actor3d_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
