// gltf_physics.cpp -- the physics world's steps, the bodies written into the pose, what it tells. See gltf_physics.h.
#include "physics_world.h"

#include <algorithm>
#include <cmath>

namespace toms::gltf {

cPhysicsWorld::cPhysicsWorld() : m_upImpl(std::make_unique<sImpl>()) {}
cPhysicsWorld::~cPhysicsWorld() { f_Clear(); }

bool cPhysicsWorld::f_Built() const { return m_upImpl->m_upSystem != nullptr; }

void cPhysicsWorld::f_Clear() {
    sImpl& l_oW = *m_upImpl;
    if (l_oW.m_upSystem) {
        for (auto& l_oC : l_oW.m_vConstraints) l_oW.m_upSystem->RemoveConstraint(l_oC);
        JPH::BodyInterface& l_oBi = l_oW.m_upSystem->GetBodyInterface();
        for (const sImpl::sSlot& l_oS : l_oW.m_vSlots) {
            l_oBi.RemoveBody(l_oS.m_oId);
            l_oBi.DestroyBody(l_oS.m_oId);
        }
    }
    l_oW.m_vConstraints.clear();
    l_oW.m_upSystem.reset();
    l_oW.m_upJobs.reset();
    l_oW.m_upTemp.reset();
    l_oW.m_oFilter = nullptr;
    l_oW.m_vSlots.clear();
    l_oW.m_mapSlotById.clear();
    l_oW.m_vNodeBody.clear();
    l_oW.m_vOrder.clear();
    l_oW.m_setNoCollide.clear();
    l_oW.m_vWarnings.clear();
    l_oW.m_mapInside.clear();
    l_oW.m_vEvents.clear();
    l_oW.m_dAcc = 0.0;
    l_oW.m_iStepCount = 0;
    l_oW.m_pModel = nullptr;
}

void cPhysicsWorld::f_Step(float l_fDt, cPose& l_oPose, int l_iMaxSteps) {
    sImpl& l_oW = *m_upImpl;
    if (!l_oW.m_upSystem || l_fDt <= 0.0f) return;
    l_oW.m_dAcc += l_fDt;
    int l_iN = 0;
    JPH::BodyInterface& l_oBi = l_oW.m_upSystem->GetBodyInterface();
    while (l_oW.m_dAcc >= m_fStep - 1e-7 && (l_iMaxSteps <= 0 || l_iN < l_iMaxSteps)) {
        // Animated bodies go where the pose puts them; triggers inside a moving body follow it.
        l_oPose.f_UpdateWorld();
        for (const sImpl::sSlot& l_oS : l_oW.m_vSlots) {
            if (l_oS.m_bAnimated) {
                const sTRS l_oT = f_Decompose(l_oPose.f_World(l_oS.m_iNode));
                l_oBi.MoveKinematic(l_oS.m_oId, f_J(l_oT.m_v3T), f_J(l_oT.m_qR), m_fStep);
            } else if (l_oS.m_iFollow >= 0) {
                JPH::RVec3 l_oP;
                JPH::Quat l_oQ;
                l_oBi.GetPositionAndRotation(l_oW.m_vSlots[(size_t)l_oS.m_iFollow].m_oId, l_oP, l_oQ);
                const sTRS l_oT = f_Decompose(f_Rt(f_G(l_oP), f_G(l_oQ)) * l_oS.m_mat4FollowRel);
                l_oBi.MoveKinematic(l_oS.m_oId, f_J(l_oT.m_v3T), f_J(l_oT.m_qR), m_fStep);
            }
        }
        l_oW.m_upSystem->Update(m_fStep, 1, l_oW.m_upTemp.get(), l_oW.m_upJobs.get());
        l_oW.m_dAcc -= m_fStep;
        l_oW.m_iStepCount++;
        l_iN++;
    }
    if (l_iMaxSteps > 0 && l_iN == l_iMaxSteps && l_oW.m_dAcc > m_fStep) l_oW.m_dAcc = 0.0;   // too far behind: drop the backlog
    if (l_iN > 0) f_WritePose(l_oPose);
}

void cPhysicsWorld::f_WritePose(cPose& l_oPose) const {
    const sImpl& l_oW = *m_upImpl;
    if (!l_oW.m_upSystem) return;
    const JPH::BodyInterface& l_oBi = l_oW.m_upSystem->GetBodyInterface();
    // Moving bodies into the pose, parents first (a body's node may sit under another body's node).
    const sModel& l_oM = *l_oW.m_pModel;
    std::vector<glm::mat4> l_vWorld(l_oM.m_vNodes.size(), glm::mat4(1.0f));
    for (int l_iNode : l_oW.m_vOrder) {
        const int l_iParent = l_oM.m_vNodes[(size_t)l_iNode].m_iParent;
        const glm::mat4 l_mat4ParentWorld = l_iParent >= 0 ? l_vWorld[(size_t)l_iParent] : glm::mat4(1.0f);
        const int l_iS = l_oW.m_vNodeBody[(size_t)l_iNode];
        if (l_iS >= 0 && l_oW.m_vSlots[(size_t)l_iS].m_bWriteBack) {
            JPH::RVec3 l_oP;
            JPH::Quat l_oQ;
            l_oBi.GetPositionAndRotation(l_oW.m_vSlots[(size_t)l_iS].m_oId, l_oP, l_oQ);
            const glm::mat4 l_mat4Desired = f_Rt(f_G(l_oP), f_G(l_oQ)) * glm::scale(glm::mat4(1.0f), l_oW.m_vSlots[(size_t)l_iS].m_v3WorldScale);
            const sTRS l_oLocal = f_Decompose(glm::inverse(l_mat4ParentWorld) * l_mat4Desired);
            l_oPose.f_SetLocal(l_iNode, l_oLocal.m_v3T, l_oLocal.m_qR, l_oPose.f_Scale(l_iNode));
        }
        l_vWorld[(size_t)l_iNode] = l_mat4ParentWorld * f_ComposeTRS(l_oPose.f_Translation(l_iNode), l_oPose.f_Rotation(l_iNode), l_oPose.f_Scale(l_iNode));
    }
    l_oPose.f_UpdateWorld();
}

void cPhysicsWorld::f_SimulateTo(double l_dSeconds, cPose& l_oPose) {
    const int l_iTarget = (int)std::floor(l_dSeconds / m_fStep + 1e-3);   // 2.5 s is 150 steps, not 149.9999
    const int l_iTodo = l_iTarget - m_upImpl->m_iStepCount;
    if (l_iTodo > 0) f_Step((float)(l_iTodo * (double)m_fStep) + 1e-6f, l_oPose, 0);
}

double cPhysicsWorld::f_Time() const { return m_upImpl->m_iStepCount * (double)m_fStep; }
int cPhysicsWorld::f_Steps() const { return m_upImpl->m_iStepCount; }

void cPhysicsWorld::f_SetGravity(const glm::vec3& l_v3G) {
    m_upImpl->m_v3Gravity = l_v3G;
    if (m_upImpl->m_upSystem) m_upImpl->m_upSystem->SetGravity(f_J(l_v3G));
}
glm::vec3 cPhysicsWorld::f_Gravity() const { return m_upImpl->m_v3Gravity; }

std::vector<sTriggerEvent> cPhysicsWorld::f_TakeEvents() {
    std::lock_guard<std::mutex> l_oG(m_upImpl->m_oEventLock);
    std::vector<sTriggerEvent> l_vOut;
    l_vOut.swap(m_upImpl->m_vEvents);
    return l_vOut;
}

std::vector<int> cPhysicsWorld::f_Inside(int l_iTriggerNode) const {
    std::lock_guard<std::mutex> l_oG(m_upImpl->m_oEventLock);
    std::vector<int> l_vOut;
    for (const auto& [l_pairKey, l_iN] : m_upImpl->m_mapInside)
        if (l_pairKey.first == l_iTriggerNode && l_iN > 0) l_vOut.push_back(l_pairKey.second);
    return l_vOut;
}

bool cPhysicsWorld::f_IsSleeping(int l_iNode) const {
    const sImpl& l_oW = *m_upImpl;
    if (!l_oW.m_upSystem || l_iNode < 0 || l_iNode >= (int)l_oW.m_vNodeBody.size() || l_oW.m_vNodeBody[(size_t)l_iNode] < 0) return false;
    return !l_oW.m_upSystem->GetBodyInterface().IsActive(l_oW.m_vSlots[(size_t)l_oW.m_vNodeBody[(size_t)l_iNode]].m_oId);
}

glm::vec3 cPhysicsWorld::f_LinearVelocity(int l_iNode) const {
    const sImpl& l_oW = *m_upImpl;
    if (!l_oW.m_upSystem || l_iNode < 0 || l_iNode >= (int)l_oW.m_vNodeBody.size() || l_oW.m_vNodeBody[(size_t)l_iNode] < 0) return glm::vec3(0.0f);
    return f_G(l_oW.m_upSystem->GetBodyInterface().GetLinearVelocity(l_oW.m_vSlots[(size_t)l_oW.m_vNodeBody[(size_t)l_iNode]].m_oId));
}

cPhysicsWorld::sStats cPhysicsWorld::f_Stats() const {
    sStats l_oSt;
    const sImpl& l_oW = *m_upImpl;
    if (!l_oW.m_upSystem) return l_oSt;
    const JPH::BodyInterface& l_oBi = l_oW.m_upSystem->GetBodyInterface();
    for (const sImpl::sSlot& l_oS : l_oW.m_vSlots) {
        switch (l_oS.m_eKind) {
        case sImpl::eKind::Dynamic:
            l_oSt.m_iDynamic++;
            if (l_oBi.IsActive(l_oS.m_oId)) l_oSt.m_iAwake++;
            break;
        case sImpl::eKind::Kinematic: l_oSt.m_iKinematic++; break;
        case sImpl::eKind::Static: l_oSt.m_iStatics++; break;
        case sImpl::eKind::Trigger: l_oSt.m_iTriggers++; break;
        }
    }
    l_oSt.m_iJoints = (int)l_oW.m_vConstraints.size();
    return l_oSt;
}

const std::vector<std::string>& cPhysicsWorld::f_Warnings() const { return m_upImpl->m_vWarnings; }

void cPhysicsWorld::f_DebugBoxes(std::vector<sPhysicsDebugBox>& l_vOut) const {
    l_vOut.clear();
    const sImpl& l_oW = *m_upImpl;
    if (!l_oW.m_upSystem) return;
    const JPH::BodyInterface& l_oBi = l_oW.m_upSystem->GetBodyInterface();
    for (const sImpl::sSlot& l_oS : l_oW.m_vSlots) {
        JPH::RefConst<JPH::Shape> l_oShape = l_oBi.GetShape(l_oS.m_oId);
        if (!l_oShape) continue;
        JPH::AABox l_oB = l_oShape->GetLocalBounds();
        if (l_oB.GetExtent().GetX() > 500.0f) l_oB = JPH::AABox(JPH::Vec3(-5, -0.05f, -5), JPH::Vec3(5, 0, 5));   // an infinite plane
        JPH::RVec3 l_oP;
        JPH::Quat l_oQ;
        l_oBi.GetPositionAndRotation(l_oS.m_oId, l_oP, l_oQ);
        sPhysicsDebugBox l_oD;
        // Jolt's body position is the shape's origin; local bounds are around the centre of mass.
        const glm::vec3 l_v3Com = f_G(l_oShape->GetCenterOfMass());
        l_oD.m_mat4World = f_Rt(f_G(l_oP), f_G(l_oQ)) * glm::translate(glm::mat4(1.0f), l_v3Com + f_G(l_oB.GetCenter()));
        l_oD.m_v3HalfExtents = f_G(l_oB.GetExtent());
        l_oD.m_eKind = l_oS.m_eKind == sImpl::eKind::Static ? sPhysicsDebugBox::eKind::Static
               : l_oS.m_eKind == sImpl::eKind::Kinematic ? sPhysicsDebugBox::eKind::Kinematic
               : l_oS.m_eKind == sImpl::eKind::Dynamic ? sPhysicsDebugBox::eKind::Dynamic : sPhysicsDebugBox::eKind::Trigger;
        l_oD.m_bSleeping = l_oS.m_eKind == sImpl::eKind::Dynamic && !l_oBi.IsActive(l_oS.m_oId);
        l_oD.m_iNode = l_oS.m_iNode;
        l_vOut.push_back(l_oD);
    }
}

}  // namespace toms::gltf
