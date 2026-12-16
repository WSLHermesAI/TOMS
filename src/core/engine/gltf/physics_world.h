// physics_world.h -- the inside of cPhysicsWorld (gltf_physics.h): its Jolt objects, bodies and events, for the .cpp files
// in this folder only. Everyone else includes gltf_physics.h, which names no Jolt type.
#pragma once
#include <Jolt/Jolt.h>   // first: every other Jolt header needs it

#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/GroupFilter.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include "gltf_physics.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace toms::gltf {

namespace Layers {
constexpr JPH::ObjectLayer g_u16Static = 0;   // static colliders: never collide with each other
constexpr JPH::ObjectLayer g_u16Moving = 1;   // kinematic, dynamic and every trigger
}
const JPH::BroadPhaseLayer g_oBpStatic(0), g_oBpMoving(1);

class cBroadPhaseLayers final : public JPH::BroadPhaseLayerInterface {
public:
    JPH::uint GetNumBroadPhaseLayers() const override { return 2; }
    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer l_u16L) const override { return l_u16L == Layers::g_u16Static ? g_oBpStatic : g_oBpMoving; }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer l) const override { return l == g_oBpStatic ? "static" : "moving"; }
#endif
};
class cObjectVsBroadPhase final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer l_u16L, JPH::BroadPhaseLayer l_oBp) const override { return l_u16L == Layers::g_u16Moving || l_oBp == g_oBpMoving; }
};
class cObjectPairs final : public JPH::ObjectLayerPairFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer l_u16A, JPH::ObjectLayer l_u16B) const override { return l_u16A == Layers::g_u16Moving || l_u16B == Layers::g_u16Moving; }
};

// ---- maths between glm and Jolt ---------------------------------------------------------------------------

inline JPH::Vec3 f_J(const glm::vec3& l_v3V) { return JPH::Vec3(l_v3V.x, l_v3V.y, l_v3V.z); }
inline JPH::Quat f_J(const glm::quat& l_qQ) { return JPH::Quat(l_qQ.x, l_qQ.y, l_qQ.z, l_qQ.w).Normalized(); }
inline glm::vec3 f_G(JPH::Vec3Arg l_oV) { return {l_oV.GetX(), l_oV.GetY(), l_oV.GetZ()}; }
inline glm::quat f_G(JPH::QuatArg l_oQ) { return glm::quat(l_oQ.GetW(), l_oQ.GetX(), l_oQ.GetY(), l_oQ.GetZ()); }

struct sTRS {
    glm::vec3 m_v3T{0.0f}, m_v3S{1.0f};
    glm::quat m_qR{1.0f, 0.0f, 0.0f, 0.0f};
};
inline sTRS f_Decompose(const glm::mat4& l_mat4M) {
    sTRS l_oO;
    l_oO.m_v3T = glm::vec3(l_mat4M[3]);
    glm::vec3 l_v3C0(l_mat4M[0]), l_v3C1(l_mat4M[1]), l_v3C2(l_mat4M[2]);
    l_oO.m_v3S = {glm::length(l_v3C0), glm::length(l_v3C1), glm::length(l_v3C2)};
    if (glm::dot(glm::cross(l_v3C0, l_v3C1), l_v3C2) < 0.0f) { l_oO.m_v3S.x = -l_oO.m_v3S.x; }
    const glm::mat3 l_mat3Rot(l_v3C0 / (l_oO.m_v3S.x != 0.0f ? l_oO.m_v3S.x : 1.0f), l_v3C1 / (l_oO.m_v3S.y != 0.0f ? l_oO.m_v3S.y : 1.0f), l_v3C2 / (l_oO.m_v3S.z != 0.0f ? l_oO.m_v3S.z : 1.0f));
    l_oO.m_qR = glm::normalize(glm::quat_cast(l_mat3Rot));
    return l_oO;
}
inline glm::mat4 f_Rt(const glm::vec3& l_v3T, const glm::quat& l_qR) { return glm::translate(glm::mat4(1.0f), l_v3T) * glm::mat4_cast(l_qR); }

// A body's two combine modes travel in its user data (bits 32..39); the low 32 bits are its slot.
constexpr int g_iFrictionShift = 32, g_iRestitutionShift = 36;

// ---- collision filters ----

inline bool f_Intersects(const std::vector<std::string>& l_vA, const std::vector<std::string>& l_vB) {
    for (const std::string& l_strX : l_vA)
        if (std::find(l_vB.begin(), l_vB.end(), l_strX) != l_vB.end()) return true;
    return false;
}
// One side's filter lets the other's systems through.
inline bool f_Lets(const sPhysicsFilter& l_oF, const sPhysicsFilter& l_oOther) {
    if (!l_oF.m_vCollideWith.empty()) return f_Intersects(l_oF.m_vCollideWith, l_oOther.m_vSystems);
    if (!l_oF.m_vNotCollideWith.empty()) return !f_Intersects(l_oF.m_vNotCollideWith, l_oOther.m_vSystems);
    return true;
}

// ---- the world ----------------------------------------------------------------------------------------------

struct cPhysicsWorld::sImpl {
    enum class eKind { Static, Kinematic, Dynamic, Trigger };
    struct sSlot {
        JPH::BodyID m_oId;
        int m_iNode = -1;                   // the body's node (the motion node, the static collider, the trigger)
        eKind m_eKind = eKind::Static;
        bool m_bAnimated = false;           // moved to the pose's transform every step
        bool m_bWriteBack = false;          // a moving body: written into the pose
        int m_iFollow = -1;                 // a trigger inside a moving body: that body's slot
        glm::mat4 m_mat4FollowRel{1.0f};       // the trigger relative to the body it follows
        int m_iReport = -1;                 // a trigger: the node its events name
        int m_iFilter = -1;
        glm::vec3 m_v3WorldScale{1.0f};      // the node's world scale at build (kept when writing back)
    };

    // Collision filters + joints' "do not collide" pairs: the group filter every body shares (group id = slot).
    class cFilter final : public JPH::GroupFilter {
    public:
        sImpl* m_pW = nullptr;
        bool CanCollide(const JPH::CollisionGroup& l_oA, const JPH::CollisionGroup& l_oB) const override {
            const JPH::uint32 l_uSa = l_oA.GetGroupID(), l_uSb = l_oB.GetGroupID();
            if (m_pW->m_setNoCollide.count({std::min(l_uSa, l_uSb), std::max(l_uSa, l_uSb)})) return false;
            if (l_uSa >= m_pW->m_vSlots.size() || l_uSb >= m_pW->m_vSlots.size()) return true;
            const int l_iFa = m_pW->m_vSlots[l_uSa].m_iFilter, l_iFb = m_pW->m_vSlots[l_uSb].m_iFilter;
            if (l_iFa < 0 || l_iFb < 0) return true;   // a collider without a filter collides with everything
            const auto& l_vFs = m_pW->m_pModel->m_oPhysics.m_vFilters;
            return f_Lets(l_vFs[(size_t)l_iFa], l_vFs[(size_t)l_iFb]) && f_Lets(l_vFs[(size_t)l_iFb], l_vFs[(size_t)l_iFa]);
        }
    };

    // Trigger enter / leave, counted per (trigger, body) pair: a compound touches through several sub-shapes.
    class cContacts final : public JPH::ContactListener {
    public:
        sImpl* m_pW = nullptr;
        void OnContactAdded(const JPH::Body& l_oA, const JPH::Body& l_oB, const JPH::ContactManifold&, JPH::ContactSettings&) override {
            if (l_oA.IsSensor() == l_oB.IsSensor()) return;
            const JPH::Body& l_oSensor = l_oA.IsSensor() ? l_oA : l_oB;
            const JPH::Body& l_oOther = l_oA.IsSensor() ? l_oB : l_oA;
            m_pW->f_Touch((int)(l_oSensor.GetUserData() & 0xFFFFFFFFu), (int)(l_oOther.GetUserData() & 0xFFFFFFFFu), +1);
        }
        void OnContactRemoved(const JPH::SubShapeIDPair& l_oPair) override {
            const int l_iS1 = m_pW->f_SlotOf(l_oPair.GetBody1ID()), l_iS2 = m_pW->f_SlotOf(l_oPair.GetBody2ID());
            if (l_iS1 < 0 || l_iS2 < 0) return;
            const bool l_bT1 = m_pW->m_vSlots[(size_t)l_iS1].m_eKind == eKind::Trigger, l_bT2 = m_pW->m_vSlots[(size_t)l_iS2].m_eKind == eKind::Trigger;
            if (l_bT1 == l_bT2) return;
            m_pW->f_Touch(l_bT1 ? l_iS1 : l_iS2, l_bT1 ? l_iS2 : l_iS1, -1);
        }
    };

    const sModel* m_pModel = nullptr;
    cBroadPhaseLayers m_oBpLayers;
    cObjectVsBroadPhase m_oObjVsBp;
    cObjectPairs m_oObjPairs;
    std::unique_ptr<JPH::TempAllocatorImpl> m_upTemp;
    std::unique_ptr<JPH::JobSystemSingleThreaded> m_upJobs;
    std::unique_ptr<JPH::PhysicsSystem> m_upSystem;
    JPH::Ref<cFilter> m_oFilter;
    cContacts m_oContacts;

    std::vector<sSlot> m_vSlots;
    std::unordered_map<JPH::uint32, int> m_mapSlotById;
    std::vector<int> m_vNodeBody;           // node -> the slot of its body (motion or static collider), -1
    std::vector<int> m_vOrder;              // nodes, parents before children
    std::set<std::pair<JPH::uint32, JPH::uint32>> m_setNoCollide;
    std::vector<JPH::Ref<JPH::Constraint>> m_vConstraints;
    std::vector<std::string> m_vWarnings;

    std::mutex m_oEventLock;
    std::map<std::pair<int, int>, int> m_mapInside;   // (trigger report node, body node) -> touching sub-shape pairs
    std::vector<sTriggerEvent> m_vEvents;

    double m_dAcc = 0.0;
    int m_iStepCount = 0;
    glm::vec3 m_v3Gravity{0.0f, -9.81f, 0.0f};

    int f_SlotOf(const JPH::BodyID& l_oId) const {
        auto l_itIt = m_mapSlotById.find(l_oId.GetIndexAndSequenceNumber());
        return l_itIt == m_mapSlotById.end() ? -1 : l_itIt->second;
    }
    void f_Touch(int l_iTriggerSlot, int l_iOtherSlot, int l_iDelta) {
        if (l_iTriggerSlot < 0 || l_iOtherSlot < 0 || l_iTriggerSlot >= (int)m_vSlots.size() || l_iOtherSlot >= (int)m_vSlots.size()) return;
        const std::pair<int, int> l_pairKey{m_vSlots[(size_t)l_iTriggerSlot].m_iReport, m_vSlots[(size_t)l_iOtherSlot].m_iNode};
        std::lock_guard<std::mutex> l_oG(m_oEventLock);
        int& l_iN = m_mapInside[l_pairKey];
        const int l_iBefore = l_iN;
        l_iN = std::max(0, l_iN + l_iDelta);
        if (l_iBefore == 0 && l_iN > 0) m_vEvents.push_back({l_pairKey.first, l_pairKey.second, true});
        if (l_iBefore > 0 && l_iN == 0) m_vEvents.push_back({l_pairKey.first, l_pairKey.second, false});
    }

    // ---- shapes (physics_shapes.cpp) ----
    JPH::RefConst<JPH::Shape> f_MeshShape(int l_iMesh, const glm::vec3& l_v3Scale, bool l_bHull, const std::string& l_strWhere);
    // A geometry at a (collider-relative) scale. `moving`: no infinite plane or triangle mesh (Jolt simulates
    // those only when static or kinematic); `dynamic`: a mesh becomes its hull.
    JPH::RefConst<JPH::Shape> f_MakeShape(const sPhysicsGeometry& l_oG, const glm::vec3& l_v3Scale, bool l_bMoving, bool l_bDynamic,
                                          const std::string& l_strWhere);

    // ---- the world made from the model, in this order (physics_build.cpp) ----
    void f_MakeSystem();      // Jolt's own system, its filters and listener
    void f_OrderNodes();      // parents before children, and the nodes an animation moves
    void f_MakeBodies(const cPose& l_oPose);            // every node with motion, with the colliders it owns
    void f_MakeStaticColliders(const cPose& l_oPose);   // a collider with no motion in its ancestry
    void f_MakeTriggers(const cPose& l_oPose);          // sensors; inside a moving body they follow it
    void f_MakeJoints(const cPose& l_oPose);            // a six-degrees-of-freedom constraint between two nodes' bodies
    void f_ApplyMaterial(JPH::BodyCreationSettings& l_oBs, int l_iMaterial) const;
    std::vector<bool> m_vAnimated;          // node -> an animation moves it (or one above it)

    // ---- helpers over the node tree ----
    int f_MotionOwner(int l_iN) const {   // the nearest node with motion, n included; -1
        for (; l_iN >= 0; l_iN = m_pModel->m_vNodes[(size_t)l_iN].m_iParent)
            if (m_pModel->m_oPhysics.m_vNodes[(size_t)l_iN].m_bHasMotion) return l_iN;
        return -1;
    }
    std::string f_NodeName(int l_iN) const {
        const std::string& l_strS = m_pModel->m_vNodes[(size_t)l_iN].m_strName;
        return "node '" + (l_strS.empty() ? std::to_string(l_iN) : l_strS) + "'";
    }

    int f_AddBody(JPH::BodyCreationSettings& l_oBs, sSlot l_oSlot) {
        const int l_iIndex = (int)m_vSlots.size();
        l_oBs.mUserData |= (JPH::uint64)(JPH::uint32)l_iIndex;
        l_oBs.mCollisionGroup = JPH::CollisionGroup(m_oFilter.GetPtr(), (JPH::CollisionGroup::GroupID)l_iIndex, 0);
        JPH::BodyInterface& l_oBi = m_upSystem->GetBodyInterface();
        JPH::Body* l_pBody = l_oBi.CreateBody(l_oBs);
        if (!l_pBody) { m_vWarnings.push_back("physics: too many bodies"); return -1; }
        const bool l_bActive = l_oBs.mMotionType != JPH::EMotionType::Static;
        l_oBi.AddBody(l_pBody->GetID(), l_bActive ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
        l_oSlot.m_oId = l_pBody->GetID();
        m_vSlots.push_back(l_oSlot);
        m_mapSlotById[l_oSlot.m_oId.GetIndexAndSequenceNumber()] = l_iIndex;
        return l_iIndex;
    }
};

}  // namespace toms::gltf
