// floor_props.cpp -- see floor_props.h.
#include "floor_props.h"

#include "floor_scenery.h"
#include "game_names.h"
#include "gltf_model.h"
#include "render_iface.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>

namespace toms {
namespace {

constexpr float g_fBumpMs = 1100.0f;
constexpr float g_fLidOpen = 1.95f;       // radians: well past upright

float f_Smooth(float l_fT) { l_fT = std::clamp(l_fT, 0.0f, 1.0f); return l_fT * l_fT * (3.0f - 2.0f * l_fT); }
float f_Spring(float l_fT) {              // up past 1 and back to it
    l_fT = std::clamp(l_fT, 0.0f, 1.0f) - 1.0f;
    return 1.0f + 2.7f * l_fT * l_fT * l_fT + 1.7f * l_fT * l_fT;
}

glm::mat4 f_Stand(const glm::vec3& l_v3At, float l_fYaw, const glm::vec3& l_v3Scale) {
    return glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), l_v3At), l_fYaw, glm::vec3(0.0f, 1.0f, 0.0f)), l_v3Scale);
}

}  // namespace

cFloorProps::cFloorProps() = default;
cFloorProps::~cFloorProps() = default;

bool cFloorProps::f_Begin(const std::string& l_strModel, double l_dClockMs) {
    m_dClockMs = l_dClockMs;
    m_nPosesUsed = 0;
    if (l_strModel != m_strModel) {   // (the realistic look has a kit of its own)
        m_strModel = l_strModel;
        m_spModel.reset();
        m_mapStill.clear();
        m_vPoses.clear();
    }
    if (!m_spModel && !l_strModel.empty()) m_spModel = m_oModels.f_Get(l_strModel);
    return f_Ready();
}

const gltf::cPose* cFloorProps::f_Still(const std::string& l_strPiece) {
    const auto l_itP = m_mapStill.find(l_strPiece);
    if (l_itP != m_mapStill.end()) return l_itP->second.get();
    gltf::cPose& l_oPose = *(m_mapStill[l_strPiece] = std::make_unique<gltf::cPose>());
    l_oPose.f_Bind(m_spModel.get());
    for (int l_iN = 0; l_iN < (int)m_spModel->m_vNodes.size(); l_iN++)
        if (m_spModel->m_vNodes[(size_t)l_iN].m_strName != l_strPiece) l_oPose.f_SetLocal(l_iN, glm::vec3(0.0f), l_oPose.f_Rotation(l_iN), glm::vec3(0.0f));   // (nothing: not drawn)
    l_oPose.f_UpdateWorld();
    return &l_oPose;
}

const gltf::cPose* cFloorProps::f_Turned(const std::string& l_strPiece, float l_fRadians) {
    const gltf::cPose* l_pStill = f_Still(l_strPiece);
    if (m_nPosesUsed == m_vPoses.size()) m_vPoses.push_back(std::make_unique<gltf::cPose>());
    gltf::cPose& l_oPose = *m_vPoses[m_nPosesUsed++];
    l_oPose = *l_pStill;
    for (int l_iN = 0; l_iN < (int)m_spModel->m_vNodes.size(); l_iN++)
        if (m_spModel->m_vNodes[(size_t)l_iN].m_strName == l_strPiece)
            l_oPose.f_SetLocal(l_iN, l_oPose.f_Translation(l_iN), glm::angleAxis(l_fRadians, glm::vec3(1.0f, 0.0f, 0.0f)), l_oPose.f_Scale(l_iN));
    l_oPose.f_UpdateWorld();
    return &l_oPose;
}

void cFloorProps::f_Draw(cIRenderer* l_pRen, const gltf::cPose* l_pPose, const glm::mat4& l_mat4Place, const glm::vec3& l_v3Tint, int l_iFogKind) {
    sWorldModel l_oW;
    l_oW.m_spModel = m_spModel;
    l_oW.m_pPose = l_pPose;
    std::copy_n(glm::value_ptr(l_mat4Place), 16, l_oW.m_arrPlace);
    for (int l_iC = 0; l_iC < 3; l_iC++) l_oW.m_arrTint[l_iC] = l_v3Tint[l_iC];
    l_oW.m_iFogKind = l_iFogKind;
    l_pRen->f_DrawWorldModel(l_oW);
}

void cFloorProps::f_DrawBox(cIRenderer* l_pRen, const sBoxLook& l_oB, const sBoxPlace& l_oP, int l_iOpenMs) {
    if (!f_Ready() || !l_pRen) return;
    float l_fLid = 0.0f, l_fSize = l_oB.m_fScale;
    glm::vec3 l_v3Squash(1.0f);
    if (l_oB.m_fOpenMs >= 0.0f) {   // crouches, springs open, and is gone at the end
        const float l_fT = l_oB.m_fOpenMs / (float)std::max(1, l_iOpenMs);
        l_fLid = g_fLidOpen * f_Spring(l_fT / 0.28f);
        const float l_fPop = std::sin(std::clamp(l_fT / 0.3f, 0.0f, 1.0f) * glm::two_pi<float>()) * 0.16f;
        l_v3Squash = glm::vec3(1.0f + l_fPop * 0.6f, 1.0f - l_fPop, 1.0f + l_fPop * 0.6f);
        l_fSize *= 1.0f - f_Smooth((l_fT - 0.78f) / 0.22f);
        if (l_fSize <= 0.01f) return;
    } else if (l_oP.m_fNear > 0.0f) {   // he is close: it cannot keep still
        const float l_fBeat = std::fabs(std::sin((float)std::fmod(m_dClockMs, 700.0) / 700.0f * glm::pi<float>()));
        l_fLid = l_oP.m_fNear * (0.10f + 0.16f * l_fBeat);
        l_v3Squash = glm::vec3(1.0f, 1.0f + 0.05f * l_oP.m_fNear * l_fBeat, 1.0f);
    }
    const glm::mat4 l_mat4At = f_Stand(l_oP.m_v3At, l_oP.m_fYaw, l_v3Squash * l_fSize);
    const glm::vec3 l_v3Wood(1.0f);
    const bool l_bShut = l_fLid < 0.01f;
    f_Draw(l_pRen, f_Still(floor_piece::g_pszBoxBase), l_mat4At, l_v3Wood, 1);
    f_Draw(l_pRen, f_Still(floor_piece::g_pszBandBase), l_mat4At, l_oB.m_v3Color, 1);
    f_Draw(l_pRen, l_bShut ? f_Still(floor_piece::g_pszBoxLid) : f_Turned(floor_piece::g_pszBoxLid, -l_fLid), l_mat4At, l_v3Wood, 1);
    f_Draw(l_pRen, l_bShut ? f_Still(floor_piece::g_pszBandLid) : f_Turned(floor_piece::g_pszBandLid, -l_fLid), l_mat4At, l_oB.m_v3Color, 1);
}

bool cFloorProps::f_Bump(const sNook& l_oN, int& l_iTimes) {
    sBump& l_oB = m_mapBumps[{l_oN.m_v2Cell.x, l_oN.m_v2Cell.y}];
    if (m_dClockMs - l_oB.m_dAtMs < g_fBumpMs) return false;
    l_oB.m_dAtMs = m_dClockMs;
    l_iTimes = ++l_oB.m_iTimes;
    return true;
}

void cFloorProps::f_DrawNook(cIRenderer* l_pRen, const sNook& l_oN, const sNookKind& l_oK, float l_fGround, const glm::vec2& l_v2Hero) {
    if (!f_Ready() || !l_pRen) return;
    const glm::vec2 l_v2Mid = glm::vec2(l_oN.m_v2Cell) + 0.5f, l_v2Out = glm::vec2(l_oN.m_v2Front - l_oN.m_v2Cell);
    float l_fYaw = std::atan2(l_v2Out.x, l_v2Out.y), l_fUp = 0.0f, l_fTall = 1.0f;
    const glm::vec2 l_v2To = l_v2Hero - l_v2Mid;
    const float l_fFar = glm::length(l_v2To);
    if (l_fFar < 4.5f && l_fFar > 0.1f)   // its head follows him
        l_fYaw += std::clamp(std::remainder(std::atan2(l_v2To.x, l_v2To.y) - l_fYaw, glm::two_pi<float>()), -0.8f, 0.8f) * f_Smooth(4.5f - l_fFar);
    l_fTall += 0.02f * std::sin((float)std::fmod(m_dClockMs, 2400.0) / 2400.0f * glm::two_pi<float>());   // it breathes
    const auto l_itB = m_mapBumps.find({l_oN.m_v2Cell.x, l_oN.m_v2Cell.y});
    const float l_fT = l_itB == m_mapBumps.end() ? 1.0f : (float)std::clamp((m_dClockMs - l_itB->second.m_dAtMs) / g_fBumpMs, 0.0, 1.0);
    if (l_fT < 1.0f) {
        const float l_fLeft = 1.0f - l_fT;
        if (l_oK.m_strMove == nook_move::g_pszSpin) {
            l_fYaw += glm::two_pi<float>() * 3.0f * f_Smooth(l_fT);
            l_fUp = 0.22f * std::sin(l_fT * glm::pi<float>());
        } else if (l_oK.m_strMove == nook_move::g_pszWiggle) {
            l_fYaw += std::sin(l_fT * 46.0f) * 0.35f * l_fLeft;
        } else if (l_oK.m_strMove == nook_move::g_pszSquash) {
            l_fTall *= 1.0f - 0.55f * std::cos(l_fT * 20.0f) * l_fLeft * l_fLeft;
        } else if (l_oK.m_strMove == nook_move::g_pszHide) {   // down out of sight, and slowly up again
            l_fTall *= 1.0f - 0.72f * (l_fT < 0.1f ? l_fT / 0.1f : 1.0f - f_Smooth((l_fT - 0.55f) / 0.45f));
        } else {                                                // hop: three, each lower
            l_fUp = std::fabs(std::sin(l_fT * 3.0f * glm::pi<float>())) * 0.42f * l_fLeft;
            l_fTall *= 1.0f + l_fUp * 0.35f;
        }
    }
    const float l_fWide = 1.0f / std::sqrt(std::max(0.2f, l_fTall));   // (as much of it as before)
    f_Draw(l_pRen, f_Still(l_oN.m_strPiece), f_Stand(glm::vec3(l_v2Mid.x, l_fGround + l_fUp, l_v2Mid.y), l_fYaw, glm::vec3(l_fWide, l_fTall, l_fWide) * l_oK.m_fScale), glm::vec3(1.0f), 0);
}

}  // namespace toms
