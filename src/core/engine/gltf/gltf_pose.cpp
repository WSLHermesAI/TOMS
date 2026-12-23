// gltf_pose.cpp -- a model's pose: its animations sampled and blended, world matrices, joints, placed cameras and lights.
#include "gltf_model.h"

#include <algorithm>
#include <cmath>

namespace toms::gltf {

namespace {

// ---- animation sampling ---------------------------------------------------------------------------

// Key segment for t: i (and i + 1), with the 0..1 position s inside it.
void f_Locate(const std::vector<float>& l_vIn, float l_fT, size_t& l_nI, float& l_fS) {
    if (l_fT <= l_vIn.front()) {
        l_nI = 0;
        l_fS = 0;
        return;
    }
    if (l_fT >= l_vIn.back()) {
        l_nI = l_vIn.size() - 1;
        l_fS = 0;
        return;
    }
    l_nI = size_t(std::upper_bound(l_vIn.begin(), l_vIn.end(), l_fT) - l_vIn.begin()) - 1;
    const float l_fDt = l_vIn[l_nI + 1] - l_vIn[l_nI];
    l_fS = l_fDt > 0 ? (l_fT - l_vIn[l_nI]) / l_fDt : 0.0f;
}

void f_SampleValue(const sSampler& l_oSm, float l_fT, bool l_bIsRotation, std::vector<float>& l_vOut) {
    const size_t l_nN = (size_t)l_oSm.m_iComponents;
    l_vOut.assign(l_nN, 0.0f);
    if (l_oSm.m_vInput.empty() || l_nN == 0) return;
    size_t l_nI;
    float l_fS;
    f_Locate(l_oSm.m_vInput, l_fT, l_nI, l_fS);
    const bool l_bLast = l_nI + 1 >= l_oSm.m_vInput.size();
    if (l_oSm.m_eInterpolation == eInterpolation::CubicSpline) {
        auto l_fnAt = [&](size_t l_nKey, int l_iPart) { return &l_oSm.m_vOutput[(l_nKey * 3 + (size_t)l_iPart) * l_nN]; };   // 0 in, 1 value, 2 out
        if (l_bLast || l_fS == 0) {
            for (size_t l_nC = 0; l_nC < l_nN; l_nC++) l_vOut[l_nC] = l_fnAt(l_nI, 1)[l_nC];
        } else {
            const float l_fDt = l_oSm.m_vInput[l_nI + 1] - l_oSm.m_vInput[l_nI];
            const float l_fS2 = l_fS * l_fS, l_fS3 = l_fS2 * l_fS;
            const float l_fH00 = 2 * l_fS3 - 3 * l_fS2 + 1, l_fH10 = l_fS3 - 2 * l_fS2 + l_fS, l_fH01 = -2 * l_fS3 + 3 * l_fS2, l_fH11 = l_fS3 - l_fS2;
            for (size_t l_nC = 0; l_nC < l_nN; l_nC++)
                l_vOut[l_nC] = l_fH00 * l_fnAt(l_nI, 1)[l_nC] + l_fH10 * l_fDt * l_fnAt(l_nI, 2)[l_nC] + l_fH01 * l_fnAt(l_nI + 1, 1)[l_nC] + l_fH11 * l_fDt * l_fnAt(l_nI + 1, 0)[l_nC];
        }
    } else if (l_oSm.m_eInterpolation == eInterpolation::Step || l_bLast || l_fS == 0) {
        for (size_t l_nC = 0; l_nC < l_nN; l_nC++) l_vOut[l_nC] = l_oSm.m_vOutput[l_nI * l_nN + l_nC];
    } else if (l_bIsRotation) {
        const float* l_pA = &l_oSm.m_vOutput[l_nI * l_nN];
        const float* l_pB = &l_oSm.m_vOutput[(l_nI + 1) * l_nN];
        const glm::quat l_qQ = glm::slerp(glm::quat(l_pA[3], l_pA[0], l_pA[1], l_pA[2]), glm::quat(l_pB[3], l_pB[0], l_pB[1], l_pB[2]), l_fS);
        l_vOut = {l_qQ.x, l_qQ.y, l_qQ.z, l_qQ.w};
    } else {
        for (size_t l_nC = 0; l_nC < l_nN; l_nC++) l_vOut[l_nC] = l_oSm.m_vOutput[l_nI * l_nN + l_nC] * (1 - l_fS) + l_oSm.m_vOutput[(l_nI + 1) * l_nN + l_nC] * l_fS;
    }
}

}  // namespace

// ---- Pose -------------------------------------------------------------------------------------------

void cPose::f_Bind(const sModel* l_pModel) {
    m_pModel = l_pModel;
    f_Reset();
}

void cPose::f_Reset() {
    if (!m_pModel) return;
    const size_t l_nN = m_pModel->m_vNodes.size();
    m_vT.resize(l_nN);
    m_vR.resize(l_nN);
    m_vS.resize(l_nN);
    m_vWeights.assign(l_nN, {});
    for (size_t l_nI = 0; l_nI < l_nN; l_nI++) {
        const sNode& l_oNode = m_pModel->m_vNodes[l_nI];
        m_vT[l_nI] = l_oNode.m_v3Translation;
        m_vR[l_nI] = l_oNode.m_qRotation;
        m_vS[l_nI] = l_oNode.m_v3Scale;
        if (l_oNode.m_iMesh >= 0) {
            const sMesh& l_oMesh = m_pModel->m_vMeshes[(size_t)l_oNode.m_iMesh];
            m_vWeights[l_nI] = l_oNode.m_vWeights.empty() ? l_oMesh.m_vWeights : l_oNode.m_vWeights;
            m_vWeights[l_nI].resize(l_oMesh.m_vWeights.size(), 0.0f);
        }
    }
    f_UpdateWorld();
}

void cPose::f_Apply(int l_iIndex, float l_fT) { f_Blend(l_iIndex, l_fT, 1.0f); }

void cPose::f_Blend(int l_iIndex, float l_fT, float l_fW) {
    if (m_pModel && l_iIndex >= 0 && l_iIndex < (int)m_pModel->m_vAnimations.size()) f_BlendClip(m_pModel->m_vAnimations[(size_t)l_iIndex], l_fT, l_fW);
}

void cPose::f_BlendClip(const sAnimation& l_oA, float l_fT, float l_fW) {
    l_fW = std::clamp(l_fW, 0.0f, 1.0f);
    if (!m_pModel || l_fW <= 0.0f) return;
    l_fT = std::clamp(l_fT, 0.0f, l_oA.m_fDuration);
    std::vector<float> l_vV;
    for (const sChannel& l_oC : l_oA.m_vChannels) {
        if (l_oC.m_iNode < 0 || l_oC.m_iNode >= (int)m_vT.size() || l_oC.m_iSampler < 0 || l_oC.m_iSampler >= (int)l_oA.m_vSamplers.size()) continue;
        const size_t l_nN = (size_t)l_oC.m_iNode;
        f_SampleValue(l_oA.m_vSamplers[(size_t)l_oC.m_iSampler], l_fT, l_oC.m_ePath == ePath::Rotation, l_vV);
        switch (l_oC.m_ePath) {
        case ePath::Translation:
            if (l_vV.size() >= 3) m_vT[l_nN] = glm::mix(m_vT[l_nN], glm::vec3(l_vV[0], l_vV[1], l_vV[2]), l_fW);
            break;
        case ePath::Scale:
            if (l_vV.size() >= 3) m_vS[l_nN] = glm::mix(m_vS[l_nN], glm::vec3(l_vV[0], l_vV[1], l_vV[2]), l_fW);
            break;
        case ePath::Rotation:
            if (l_vV.size() >= 4) {
                const glm::quat l_qQ = glm::normalize(glm::quat(l_vV[3], l_vV[0], l_vV[1], l_vV[2]));
                m_vR[l_nN] = l_fW >= 1.0f ? l_qQ : glm::normalize(glm::slerp(m_vR[l_nN], l_qQ, l_fW));
            }
            break;
        case ePath::Weights:
            for (size_t l_nK = 0; l_nK < l_vV.size() && l_nK < m_vWeights[l_nN].size(); l_nK++) m_vWeights[l_nN][l_nK] = m_vWeights[l_nN][l_nK] * (1 - l_fW) + l_vV[l_nK] * l_fW;
            break;
        }
    }
}

void cPose::f_UpdateWorld() {
    if (!m_pModel) return;
    const size_t l_nN = m_pModel->m_vNodes.size();
    m_vWorld.assign(l_nN, glm::mat4(1.0f));
    // Parents first: walk down from every root (files do not promise parents come first).
    std::vector<int> l_vStack;
    for (size_t l_nI = 0; l_nI < l_nN; l_nI++)
        if (m_pModel->m_vNodes[l_nI].m_iParent < 0) l_vStack.push_back((int)l_nI);
    while (!l_vStack.empty()) {
        const int l_iI = l_vStack.back();
        l_vStack.pop_back();
        const sNode& l_oNode = m_pModel->m_vNodes[(size_t)l_iI];
        const glm::mat4 l_mat4Local = f_ComposeTRS(m_vT[(size_t)l_iI], m_vR[(size_t)l_iI], m_vS[(size_t)l_iI]);
        m_vWorld[(size_t)l_iI] = l_oNode.m_iParent >= 0 ? m_vWorld[(size_t)l_oNode.m_iParent] * l_mat4Local : l_mat4Local;
        for (int l_iC : l_oNode.m_vChildren) l_vStack.push_back(l_iC);
    }
}

void cPose::f_JointMatrices(int l_iSkin, std::vector<glm::mat4>& l_vOut) const {
    l_vOut.clear();
    if (!m_pModel || l_iSkin < 0 || l_iSkin >= (int)m_pModel->m_vSkins.size()) return;
    const sSkin& l_oS = m_pModel->m_vSkins[(size_t)l_iSkin];
    l_vOut.resize(std::min(l_oS.m_vJoints.size(), (size_t)g_iMaxJoints));
    for (size_t l_nJ = 0; l_nJ < l_vOut.size(); l_nJ++) l_vOut[l_nJ] = m_vWorld[(size_t)l_oS.m_vJoints[l_nJ]] * l_oS.m_vInverseBind[l_nJ];
}

std::vector<sPlacedCamera> cPose::f_Cameras() const {
    std::vector<sPlacedCamera> l_vOut;
    if (!m_pModel) return l_vOut;
    for (size_t l_nI = 0; l_nI < m_pModel->m_vNodes.size() && l_nI < m_vWorld.size(); l_nI++) {
        const int l_iCam = m_pModel->m_vNodes[l_nI].m_iCamera;
        if (l_iCam < 0 || l_iCam >= (int)m_pModel->m_vCameras.size()) continue;
        sPlacedCamera l_oP;
        l_oP.m_iCamera = l_iCam;
        l_oP.m_iNode = (int)l_nI;
        const glm::mat4& l_mat4W = m_vWorld[l_nI];
        // Rotation only: a scaled (or mirrored) node must not stretch the view.
        glm::vec3 l_v3Z = glm::vec3(l_mat4W[2]), l_v3Y = glm::vec3(l_mat4W[1]);
        l_v3Z = glm::length(l_v3Z) > 0 ? glm::normalize(l_v3Z) : glm::vec3(0, 0, 1);
        glm::vec3 l_v3X = glm::cross(l_v3Y, l_v3Z);
        l_v3X = glm::length(l_v3X) > 0 ? glm::normalize(l_v3X) : glm::vec3(1, 0, 0);
        l_v3Y = glm::cross(l_v3Z, l_v3X);
        l_oP.m_mat4World = glm::mat4(glm::vec4(l_v3X, 0), glm::vec4(l_v3Y, 0), glm::vec4(l_v3Z, 0), l_mat4W[3]);
        l_vOut.push_back(l_oP);
    }
    return l_vOut;
}

std::vector<sPlacedLight> cPose::f_Lights() const {
    std::vector<sPlacedLight> l_vOut;
    if (!m_pModel) return l_vOut;
    for (size_t l_nI = 0; l_nI < m_pModel->m_vNodes.size() && l_nI < m_vWorld.size(); l_nI++) {
        const int l_iL = m_pModel->m_vNodes[l_nI].m_iLight;
        if (l_iL < 0 || l_iL >= (int)m_pModel->m_vLights.size()) continue;
        sPlacedLight l_oP;
        l_oP.m_iLight = l_iL;
        l_oP.m_v3Position = glm::vec3(m_vWorld[l_nI][3]);
        const glm::vec3 l_v3D = -glm::vec3(m_vWorld[l_nI][2]);
        l_oP.m_v3Direction = glm::length(l_v3D) > 0 ? glm::normalize(l_v3D) : glm::vec3(0, 0, -1);
        l_vOut.push_back(l_oP);
    }
    return l_vOut;
}

bool cPose::f_Bounds(glm::vec3& l_v3Mn, glm::vec3& l_v3Mx) const {
    if (!m_pModel || m_pModel->m_vScenes.empty()) return false;
    bool l_bAny = false;
    auto l_fnAdd = [&](const glm::vec3& l_v3P) {
        if (!l_bAny) l_v3Mn = l_v3Mx = l_v3P;
        l_v3Mn = glm::min(l_v3Mn, l_v3P);
        l_v3Mx = glm::max(l_v3Mx, l_v3P);
        l_bAny = true;
    };
    const sScene& l_oSc = m_pModel->m_vScenes[(size_t)std::clamp(m_pModel->m_iScene, 0, (int)m_pModel->m_vScenes.size() - 1)];
    std::vector<int> l_vStack(l_oSc.m_vRoots.begin(), l_oSc.m_vRoots.end());
    std::vector<glm::mat4> l_vJoints;
    while (!l_vStack.empty()) {
        const int l_iI = l_vStack.back();
        l_vStack.pop_back();
        const sNode& l_oNode = m_pModel->m_vNodes[(size_t)l_iI];
        for (int l_iC : l_oNode.m_vChildren) l_vStack.push_back(l_iC);
        if (l_oNode.m_iMesh < 0) continue;
        const sMesh& l_oMesh = m_pModel->m_vMeshes[(size_t)l_oNode.m_iMesh];
        if (l_oNode.m_iSkin >= 0) {   // skinned on the CPU: the bind pose box can be far off
            f_JointMatrices(l_oNode.m_iSkin, l_vJoints);
            for (const sPrimitive& l_oP : l_oMesh.m_vPrimitives) {
                if (!l_oP.f_Skinned()) continue;
                for (size_t l_nV = 0; l_nV < l_oP.m_vPosition.size(); l_nV++) {
                    glm::mat4 l_mat4SkinM(0.0f);
                    for (int l_iK = 0; l_iK < 4; l_iK++) {
                        const int l_iJ = (int)l_oP.m_vJoints[l_nV][l_iK];
                        if (l_oP.m_vWeights[l_nV][l_iK] > 0 && l_iJ >= 0 && l_iJ < (int)l_vJoints.size()) l_mat4SkinM += l_oP.m_vWeights[l_nV][l_iK] * l_vJoints[(size_t)l_iJ];
                    }
                    l_fnAdd(glm::vec3(l_mat4SkinM * glm::vec4(l_oP.m_vPosition[l_nV], 1.0f)));
                }
            }
            continue;
        }
        const std::vector<glm::mat4> l_vOne{glm::mat4(1.0f)};
        const std::vector<glm::mat4>& l_vInst = l_oNode.m_vInstances.empty() ? l_vOne : l_oNode.m_vInstances;
        for (const sPrimitive& l_oP : l_oMesh.m_vPrimitives) {
            glm::vec3 l_v3Bmin = l_oP.m_v3BoundsMin, l_v3Bmax = l_oP.m_v3BoundsMax;
            if (!l_oP.m_vTargets.empty()) {   // morphed: the box of the morphed positions
                std::vector<glm::vec3> l_vMp, l_vMn2;
                std::vector<glm::vec4> l_vMt;
                f_Morph(l_oP, m_vWeights[(size_t)l_iI], l_vMp, l_vMn2, l_vMt);
                if (!l_vMp.empty()) l_v3Bmin = l_v3Bmax = l_vMp[0];
                for (const glm::vec3& l_v3V : l_vMp) {
                    l_v3Bmin = glm::min(l_v3Bmin, l_v3V);
                    l_v3Bmax = glm::max(l_v3Bmax, l_v3V);
                }
            }
            for (const glm::mat4& l_mat4Im : l_vInst)
                for (int l_iC = 0; l_iC < 8; l_iC++) {
                    const glm::vec3 l_v3Corner((l_iC & 1) ? l_v3Bmax.x : l_v3Bmin.x, (l_iC & 2) ? l_v3Bmax.y : l_v3Bmin.y, (l_iC & 4) ? l_v3Bmax.z : l_v3Bmin.z);
                    l_fnAdd(glm::vec3(m_vWorld[(size_t)l_iI] * l_mat4Im * glm::vec4(l_v3Corner, 1.0f)));
                }
        }
    }
    return l_bAny;
}

// ---- clips from another file --------------------------------------------------------------------------

int f_NodeByName(const sModel& l_oModel, const std::string& l_strName) {
    for (size_t l_nI = 0; l_nI < l_oModel.m_vNodes.size(); l_nI++)
        if (l_oModel.m_vNodes[l_nI].m_strName == l_strName) return (int)l_nI;
    return -1;
}

std::vector<sAnimation> f_ClipsFor(const sModel& l_oClips, const sModel& l_oModel, std::vector<std::string>* l_pMissing) {
    std::vector<int> l_vTo(l_oClips.m_vNodes.size(), -1);   // a node of the clips' file -> the model's
    for (size_t l_nI = 0; l_nI < l_vTo.size(); l_nI++) l_vTo[l_nI] = f_NodeByName(l_oModel, l_oClips.m_vNodes[l_nI].m_strName);
    std::vector<sAnimation> l_vOut;
    for (const sAnimation& l_oA : l_oClips.m_vAnimations) {
        sAnimation l_oB;
        l_oB.m_strName = l_oA.m_strName;
        l_oB.m_fDuration = l_oA.m_fDuration;
        for (const sChannel& l_oC : l_oA.m_vChannels) {
            if (l_oC.m_iNode < 0 || l_oC.m_iNode >= (int)l_vTo.size() || l_oC.m_iSampler < 0 || l_oC.m_iSampler >= (int)l_oA.m_vSamplers.size()) continue;
            const sNode& l_oFrom = l_oClips.m_vNodes[(size_t)l_oC.m_iNode];
            const int l_iTo = l_vTo[(size_t)l_oC.m_iNode];
            if (l_iTo < 0) {
                if (l_pMissing && std::find(l_pMissing->begin(), l_pMissing->end(), l_oFrom.m_strName) == l_pMissing->end()) l_pMissing->push_back(l_oFrom.m_strName);
                continue;
            }
            sSampler l_oS = l_oA.m_vSamplers[(size_t)l_oC.m_iSampler];
            if (l_oC.m_ePath == ePath::Translation && l_oS.m_iComponents == 3) {   // from this model's own rest
                const glm::vec3 l_v3Off = l_oModel.m_vNodes[(size_t)l_iTo].m_v3Translation - l_oFrom.m_v3Translation;
                const bool l_bSpline = l_oS.m_eInterpolation == eInterpolation::CubicSpline;
                for (size_t l_nK = 0; l_nK + 2 < l_oS.m_vOutput.size(); l_nK += 3) {
                    if (l_bSpline && (l_nK / 3) % 3 != 1) continue;   // (a spline's tangents are no places)
                    for (int l_iI = 0; l_iI < 3; l_iI++) l_oS.m_vOutput[l_nK + (size_t)l_iI] += l_v3Off[l_iI];
                }
            }
            sChannel l_oD = l_oC;
            l_oD.m_iNode = l_iTo;
            l_oD.m_iSampler = (int)l_oB.m_vSamplers.size();
            l_oB.m_vSamplers.push_back(std::move(l_oS));
            l_oB.m_vChannels.push_back(l_oD);
        }
        l_vOut.push_back(std::move(l_oB));
    }
    return l_vOut;
}

}  // namespace toms::gltf
