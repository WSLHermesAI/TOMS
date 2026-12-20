// anim_set_test.cpp -- animation sets (anim_set.h; docs/engine/05_ANIMATION.md "Animation sets"): the .animset file
// (read, written, its paths joined and made relative), the character rig with a weapon in each hand (cCharacterRig:
// the far one at hand_far, the character's clip deciding the end), and every shipped set under media/anim/sets: its
// files are there, its character has the hands, its weapons their idle. Runs in assets/. No GPU.
#include "anim_clip.h"
#include "anim_player.h"
#include "anim_set.h"
#include "vfs.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>

using namespace toms::anim;

namespace {
int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s  (line %d)\n", msg, __LINE__); ++g_iFail; } } while (0)

sClip f_Clip(const std::string& l_strName, float l_fLength, int l_iPlays, std::initializer_list<const char*> l_ilKids) {
    sClip l_oC;
    l_oC.m_strName = l_strName;
    l_oC.m_fLength = l_fLength;
    l_oC.m_iPlayCount = l_iPlays;
    l_oC.m_oRoot.m_strName = "root";
    for (const char* l_pszK : l_ilKids) {
        sNode l_oN;
        l_oN.m_strName = l_pszK;
        l_oC.m_oRoot.m_vChildren.push_back(l_oN);
    }
    return l_oC;
}
}  // namespace

int main() {
    {   // the file
        sAnimSet l_oS;
        CHECK(f_ParseAnimSet(R"({"version": 1, "character": "../hero_swing.anim", "held": "../weapons/sword.anim"})", l_oS),
              "a set parses");
        CHECK(l_oS.m_strCharacter == "../hero_swing.anim" && l_oS.m_strHeld == "../weapons/sword.anim" && l_oS.m_strHeldFar.empty(),
              "its character and weapon; no far-hand weapon");
        CHECK(!f_ParseAnimSet(R"({"held": "x.anim"})", l_oS) && !f_ParseAnimSet("not json", l_oS), "no character / not JSON: not a set");
        const sAnimSet l_oR = f_Resolved(l_oS, "anim/sets/sword.animset");
        CHECK(l_oR.m_strCharacter == "anim/hero_swing.anim" && l_oR.m_strHeld == "anim/weapons/sword.anim", "paths joined to the set's folder");
        CHECK(f_Resolved(l_oS, "C:\\game\\anim\\sets\\sword.animset").m_strHeld == "C:/game/anim/weapons/sword.anim", "a Windows path");
        CHECK(f_RelativeTo("anim/weapons/sword.anim", "anim/sets/sword.animset") == "../weapons/sword.anim", "relative: up and down");
        CHECK(f_RelativeTo("D:/a/anim/hero.anim", "D:/a/anim/sets/x.animset") == "../hero.anim", "relative: absolute paths");
        CHECK(f_RelativeTo("anim/sets/far.anim", "anim/sets/x.animset") == "far.anim", "relative: the same folder");
        sAnimSet l_oBack;
        l_oS.m_strHeldFar = "../weapons/dagger.anim";
        CHECK(f_ParseAnimSet(f_AnimSetToJson(l_oS), l_oBack) && l_oBack.m_strCharacter == l_oS.m_strCharacter &&
                  l_oBack.m_strHeld == l_oS.m_strHeld && l_oBack.m_strHeldFar == l_oS.m_strHeldFar, "written and read back");
    }
    {   // the rig: a weapon in each hand; the character's one-shot clip decides the end, not a weapon's looping idle
        const sClip l_oBody = f_Clip("attack", 0.5f, 1, {"hand", "hand_far"});
        const sClip l_oIdle = f_Clip(g_pszHeldIdleClip, 1.0f, -1, {"weapon"});
        cCharacterRig l_oRig;
        l_oRig.f_Play(&l_oBody, &l_oIdle, &l_oIdle);
        CHECK(l_oRig.f_Held() == &l_oIdle && l_oRig.f_HeldFar() == &l_oIdle, "both weapons play");
        l_oRig.f_Update(300);
        CHECK(!l_oRig.f_Finished(), "not finished before the character's clip ends");
        l_oRig.f_Update(300);
        CHECK(l_oRig.f_Finished(), "finished when the character's clip ends (the weapons loop their idle)");
        const std::vector<sNodePose>& l_vNow = l_oRig.f_CharacterPlayer().f_PosesNow();
        glm::mat3 l_mat3Far;
        CHECK(l_vNow.size() == 3 && f_AttachPlacement(l_vNow, "hand_far", glm::mat3(1.0f), l_mat3Far), "the far hand is found for the second weapon");
    }
    {   // a change of clip blends from the clip before (cCharacterRig: g_fRigBlendSeconds), rotations the short way round
        sClip l_oA = f_Clip("charge", 1.0f, -1, {"hand"});
        sClip l_oB = f_Clip("attack", 1.0f, 1, {"hand"});
        l_oA.m_oRoot.m_vChildren[0].m_v3Rot = {0, 0, 170};
        l_oB.m_oRoot.m_vChildren[0].m_v3Pos = {100, 0, 0};
        l_oB.m_oRoot.m_vChildren[0].m_v3Rot = {0, 0, -170};
        auto l_fnHand = [](const cCharacterRig& l_oR) {
            glm::mat3 l_mat3H;
            f_AttachPlacement(l_oR.f_CharacterPlayer().f_PosesNow(), "hand", glm::mat3(1.0f), l_mat3H);
            return l_mat3H;
        };
        cCharacterRig l_oRig;
        sClip l_oCopy = l_oA;   // the fighter view plays a fitted copy and overwrites it at the next clip
        l_oRig.f_Play(&l_oCopy, nullptr);
        l_oRig.f_Update(16);
        CHECK(std::abs(l_fnHand(l_oRig)[2].x) < 0.01f, "the first clip: no blend (nothing before it)");
        l_oCopy = l_oB;
        l_oRig.f_Play(&l_oCopy, nullptr);
        glm::mat3 l_mat3H = l_fnHand(l_oRig);
        CHECK(std::abs(l_mat3H[2].x) < 0.01f, "the next clip starts where the one before left the hand");
        l_oRig.f_Update(int(g_fRigBlendSeconds * 500));
        l_mat3H = l_fnHand(l_oRig);
        CHECK(l_mat3H[2].x > 30 && l_mat3H[2].x < 70, "half way: half way there");
        CHECK(l_mat3H[0].x < -0.98f, "half way round the short way (pointing at 180, not 0)");
        l_oRig.f_Update(int(g_fRigBlendSeconds * 500) + 16);
        l_mat3H = l_fnHand(l_oRig);
        CHECK(std::abs(l_mat3H[2].x - 100) < 0.01f, "after the blend: the new clip's own pose");
        l_oRig.f_SetBlendSeconds(0);
        l_oRig.f_Play(&l_oA, nullptr);
        CHECK(std::abs(l_fnHand(l_oRig)[2].x) < 0.01f, "blend 0: the clip's pose at once");
    }
    {   // joints going opposite ways round (the elbow +190, the hand -175): the hand's turn on the screen changes only 15 degrees,
        // and the blend must not spin it a whole turn on the way (the staff upside down for a frame, 2026-12-20)
        auto l_fnArm = [](const char* l_pszName, float l_fElbow, float l_fHand) {
            sClip l_oC = f_Clip(l_pszName, 1.0f, -1, {"elbow"});
            sNode l_oHand;
            l_oHand.m_strName = "hand";
            l_oHand.m_v3Pos = {0, 10, 0};
            l_oHand.m_v3Rot = {0, 0, l_fHand};
            l_oC.m_oRoot.m_vChildren[0].m_v3Rot = {0, 0, l_fElbow};
            l_oC.m_oRoot.m_vChildren[0].m_vChildren.push_back(l_oHand);
            return l_oC;
        };
        const sClip l_oA = l_fnArm("charge", 0.0f, 0.0f), l_oB = l_fnArm("miss", 190.0f, -175.0f);
        cCharacterRig l_oRig;
        l_oRig.f_Play(&l_oA, nullptr);
        l_oRig.f_Update(16);
        l_oRig.f_CharacterPlayer().f_PosesNow();
        l_oRig.f_Play(&l_oB, nullptr);
        float l_fWorst = 0;
        for (int l_iStep = 0; l_iStep < 8; l_iStep++) {
            glm::mat3 l_mat3H;
            f_AttachPlacement(l_oRig.f_CharacterPlayer().f_PosesNow(), "hand", glm::mat3(1.0f), l_mat3H);
            l_fWorst = std::max(l_fWorst, std::abs(std::atan2(l_mat3H[0].y, l_mat3H[0].x)) * 57.2958f);
            l_oRig.f_Update(16);
        }
        CHECK(l_fWorst < 16.0f, "a weapon whose turn changes little does not spin through the blend");
    }
    {   // the shipped sets (make_hero_set.py): every file there, the hands in every clip, each weapon its idle
        int l_iSets = 0;
        std::error_code l_oEc;
        for (const auto& l_oE : std::filesystem::directory_iterator("media/anim/sets", l_oEc)) {
            if (l_oE.path().extension() != ".animset") continue;
            const std::string l_strSet = "media/anim/sets/" + l_oE.path().filename().string();
            std::string l_strText;
            sAnimSet l_oS;
            if (!toms::f_VfsReadAll(l_strSet, l_strText) || !f_ParseAnimSet(l_strText, l_oS)) { CHECK(false, ("reads " + l_strSet).c_str()); continue; }
            const sAnimSet l_oR = f_Resolved(l_oS, l_strSet);
            sAnimFile l_oChar, l_oHeld;
            std::string l_strC, l_strH;
            const bool l_bChar = toms::f_VfsReadAll(l_oR.m_strCharacter, l_strC) && f_ParseAnim(l_strC, l_oChar);
            const bool l_bHeld = toms::f_VfsReadAll(l_oR.m_strHeld, l_strH) && f_ParseAnim(l_strH, l_oHeld);
            CHECK(l_bChar && l_bHeld, (l_strSet + ": its character and its weapon read").c_str());
            bool l_bHands = !l_oChar.m_vClips.empty();
            for (const sClip& l_oC : l_oChar.m_vClips)
                l_bHands = l_bHands && f_FindNode(l_oC.m_oRoot, "hand") && f_FindNode(l_oC.m_oRoot, "hand_far");
            CHECK(l_bHands, (l_strSet + ": every character clip has hand and hand_far").c_str());
            CHECK(l_oHeld.f_Find(g_pszHeldIdleClip) != nullptr, (l_strSet + ": the weapon has its idle").c_str());
            for (const char* l_pszState : {"idle", "charge", "attack", "miss", "win", "lose", "hurt"})
                CHECK(l_oChar.f_Find(l_pszState) != nullptr, (l_strSet + ": the character has the battle clip " + l_pszState).c_str());
            l_iSets++;
        }
        CHECK(l_iSets >= 9, "the nine weapons' sets are there");
    }
    if (g_iFail) { std::printf("anim_set_test: %d failure(s)\n", g_iFail); return 1; }
    std::printf("anim_set_test: all passed\n");
    return 0;
}
