// gltf_clip_import_test.cpp -- animations from another file (gltf_clip_import.h), on the game's own fighters: a boss finds its
// clips by itself, plays them, and another file takes their place; a file that does not fit changes nothing.
//
// Run (in assets/): ./toms_tests gltf_clip_import_test
#include "gltf_clip_import.h"

#include "gltf_model.h"

#include <glm/glm.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

using namespace toms::gltf;
namespace fs = std::filesystem;

namespace {

int g_iChecks = 0, g_iFails = 0;

void f_Check(bool l_bOk, const char* l_pszWhat) {
    ++g_iChecks;
    if (l_bOk) return;
    ++g_iFails;
    std::fprintf(stderr, "  FAIL: %s\n", l_pszWhat);
}

std::string f_FileName(const std::string& l_strFile) { return fs::u8path(l_strFile).filename().u8string(); }

}  // namespace

int main() {
    const fs::path l_oActors = fs::path("media") / "actors3d";
    auto l_fnFile = [&](const char* l_pszName) { return (l_oActors / l_pszName).u8string(); };
    const std::string l_strBoss = l_fnFile("boss_gearjaw.glb"), l_strClips = l_fnFile("boss_clips.glb");

    // Which clips belong to which model
    const std::vector<std::string> l_vBoss = f_ClipFilesFor(l_strBoss);
    f_Check(l_vBoss.size() == 1 && f_FileName(l_vBoss[0]) == "boss_clips.glb", "a boss has the bosses' clips, from the fighter it is based on");
    f_Check(f_ClipFilesFor(l_fnFile("hero_battle.glb")).size() == 3, "the hero has three: sword, staff and bow");
    f_Check(f_ClipFilesFor(l_fnFile("weapon_bow.glb")).size() == 1, "the bow has its own");
    f_Check(f_ClipFilesFor(l_fnFile("nobody.glb")).empty(), "a model the game does not know has none");
    f_Check(f_ClipFilesFor("nowhere/model.glb").empty(), "a model outside the game has none");

    // What a file holds
    f_Check(f_HoldsOnlyClips(l_strClips), "the clips' file holds only clips");
    f_Check(!f_HoldsOnlyClips(l_strBoss), "a boss's file is a model");
    f_Check(!f_HoldsOnlyClips(l_fnFile("nobody.glb")), "a missing file is no clips' file");

    sModel l_oM;
    std::string l_strSaid;
    f_Check(f_LoadModel(l_strBoss, l_oM, &l_strSaid) && l_oM.m_vAnimations.empty(), "the boss loads and has no animation of its own");
    sClipImport l_oImport;

    // Files that do not fit leave the model alone
    f_Check(!f_ImportClips(l_fnFile("nobody.glb"), l_oM, l_oImport, l_strSaid) && !l_strSaid.empty(), "a missing file says so");
    f_Check(!f_ImportClips(l_strBoss, l_oM, l_oImport, l_strSaid), "a file without animations is refused");
    f_Check(!f_ImportClips(l_fnFile("weapon_bow_clips.glb"), l_oM, l_oImport, l_strSaid), "clips for other bones are refused");
    f_Check(l_oM.m_vAnimations.empty() && l_oImport.m_strFile.empty(), "and nothing was put in");

    // The right one moves it
    f_Check(f_ImportClips(l_strClips, l_oM, l_oImport, l_strSaid) && l_oM.m_vAnimations.size() == 13, "the bosses' 13 clips");
    cPose l_oPose;
    l_oPose.f_Bind(&l_oM);
    l_oPose.f_UpdateWorld();
    const std::vector<glm::mat4> l_vRest = l_oPose.f_Worlds();
    int l_iAttack = -1;
    for (size_t l_nI = 0; l_nI < l_oM.m_vAnimations.size(); l_nI++) if (l_oM.m_vAnimations[l_nI].m_strName == "attack") l_iAttack = (int)l_nI;
    f_Check(l_iAttack >= 0, "the attack is among them");
    if (l_iAttack >= 0) l_oPose.f_Apply(l_iAttack, l_oM.m_vAnimations[(size_t)l_iAttack].m_fDuration * 0.5f);
    l_oPose.f_UpdateWorld();
    float l_fMost = 0.0f;
    for (size_t l_nI = 0; l_nI < l_vRest.size(); l_nI++) l_fMost = glm::max(l_fMost, glm::length(glm::vec3(l_oPose.f_Worlds()[l_nI][3] - l_vRest[l_nI][3])));
    f_Check(l_fMost > 0.02f, "the attack moves its bones");

    // Again, or another file: in place of the last one, behind the model's own
    f_Check(f_ImportClips(l_strClips, l_oM, l_oImport, l_strSaid) && l_oM.m_vAnimations.size() == 13, "the same file again does not double them");
    sModel l_oOwn;
    f_LoadModel(l_strBoss, l_oOwn, &l_strSaid);
    l_oOwn.m_vAnimations.resize(1);
    l_oOwn.m_vAnimations[0].m_strName = "own";
    sClipImport l_oSecond;
    f_ImportClips(l_strClips, l_oOwn, l_oSecond, l_strSaid);
    f_ImportClips(l_strClips, l_oOwn, l_oSecond, l_strSaid);
    f_Check(l_oOwn.m_vAnimations.size() == 14 && l_oOwn.m_vAnimations[0].m_strName == "own", "the model's own animation stays, first");

    std::printf("gltf_clip_import_test: %d checks, %d failed\n", g_iChecks, g_iFails);
    return g_iFails == 0 ? 0 : 1;
}
