// physics_build.cpp -- cPhysicsWorld::f_Build: the Jolt world made from a model's physics data: its rigid bodies, static
// colliders, triggers and joints.
#include "physics_world.h"

#include <Jolt/Core/Factory.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Constraints/SixDOFConstraint.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/RegisterTypes.h>

#include <algorithm>
#include <cfloat>
#include <cmath>

namespace toms::gltf {

namespace {

// ---- Jolt set-up, once per process ------------------------------------------------------------------------

void f_InitJolt() {
    static std::once_flag l_oOnce;
    std::call_once(l_oOnce, [] {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory();   // kept for the life of the process
        JPH::RegisterTypes();
    });
}

// ---- friction / restitution combine (KHR: average > minimum > maximum > multiply; none: Jolt's defaults) -----
ePhysicsCombine f_ModeOf(JPH::uint64 l_u64Ud, int l_iShift) { return ePhysicsCombine((l_u64Ud >> l_iShift) & 0xF); }
float f_Combine(float l_fA, float l_fB, ePhysicsCombine l_eMa, ePhysicsCombine l_eMb, bool l_bFriction) {
    auto l_fnHas = [&](ePhysicsCombine l_eC) { return l_eMa == l_eC || l_eMb == l_eC; };
    if (l_fnHas(ePhysicsCombine::Average)) return 0.5f * (l_fA + l_fB);
    if (l_fnHas(ePhysicsCombine::Minimum)) return std::min(l_fA, l_fB);
    if (l_fnHas(ePhysicsCombine::Maximum)) return std::max(l_fA, l_fB);
    if (l_fnHas(ePhysicsCombine::Multiply)) return l_fA * l_fB;
    return l_bFriction ? std::sqrt(l_fA * l_fB) : std::max(l_fA, l_fB);
}
float f_CombineFriction(const JPH::Body& l_oA, const JPH::SubShapeID&, const JPH::Body& l_oB, const JPH::SubShapeID&) {
    return f_Combine(l_oA.GetFriction(), l_oB.GetFriction(), f_ModeOf(l_oA.GetUserData(), g_iFrictionShift), f_ModeOf(l_oB.GetUserData(), g_iFrictionShift), true);
}
float f_CombineRestitution(const JPH::Body& l_oA, const JPH::SubShapeID&, const JPH::Body& l_oB, const JPH::SubShapeID&) {
    return f_Combine(l_oA.GetRestitution(), l_oB.GetRestitution(), f_ModeOf(l_oA.GetUserData(), g_iRestitutionShift),
                   f_ModeOf(l_oB.GetUserData(), g_iRestitutionShift), false);
}

}  // namespace

void cPhysicsWorld::sImpl::f_ApplyMaterial(JPH::BodyCreationSettings& l_oBs, int l_iMaterial) const {
    if (l_iMaterial < 0) { l_oBs.mFriction = 0.6f; l_oBs.mRestitution = 0.0f; return; }
    const sPhysicsMaterial& l_oM = m_pModel->m_oPhysics.m_vMaterials[(size_t)l_iMaterial];
    l_oBs.mFriction = l_oM.m_fDynamicFriction;
    l_oBs.mRestitution = l_oM.m_fRestitution;
    l_oBs.mUserData = ((JPH::uint64)l_oM.m_eFrictionCombine << g_iFrictionShift) | ((JPH::uint64)l_oM.m_eRestitutionCombine << g_iRestitutionShift);
}

void cPhysicsWorld::sImpl::f_MakeSystem() {
    sImpl& l_oW = *this;
    l_oW.m_upTemp = std::make_unique<JPH::TempAllocatorImpl>(16 * 1024 * 1024);
    l_oW.m_upJobs = std::make_unique<JPH::JobSystemSingleThreaded>(JPH::cMaxPhysicsJobs);   // one thread: deterministic
    l_oW.m_upSystem = std::make_unique<JPH::PhysicsSystem>();
    l_oW.m_upSystem->Init(8192, 0, 16384, 8192, l_oW.m_oBpLayers, l_oW.m_oObjVsBp, l_oW.m_oObjPairs);
    l_oW.m_upSystem->SetGravity(f_J(l_oW.m_v3Gravity));
    l_oW.m_upSystem->SetCombineFriction(f_CombineFriction);
    l_oW.m_upSystem->SetCombineRestitution(f_CombineRestitution);
    l_oW.m_oFilter = new cFilter();
    l_oW.m_oFilter->m_pW = &l_oW;
    l_oW.m_oContacts.m_pW = &l_oW;
    l_oW.m_upSystem->SetContactListener(&l_oW.m_oContacts);
}

void cPhysicsWorld::sImpl::f_OrderNodes() {
    sImpl& l_oW = *this;
    const sModel& l_oModel = *m_pModel;
    const size_t l_nNn = l_oModel.m_vNodes.size();
    // Nodes in parent-before-child order, and the ones an animation moves (with their descendants).
    m_vAnimated.assign(l_nNn, false);
    for (const sAnimation& l_oA : l_oModel.m_vAnimations)
        for (const sChannel& l_oC : l_oA.m_vChannels)
            if (l_oC.m_iNode >= 0 && l_oC.m_iNode < (int)l_nNn && l_oC.m_ePath != ePath::Weights) m_vAnimated[(size_t)l_oC.m_iNode] = true;
    for (size_t l_nI = 0; l_nI < l_nNn; l_nI++)
        if (l_oModel.m_vNodes[l_nI].m_iParent < 0) {
            std::vector<int> l_vStack{(int)l_nI};
            while (!l_vStack.empty()) {
                const int l_iN = l_vStack.back();
                l_vStack.pop_back();
                l_oW.m_vOrder.push_back(l_iN);
                for (int l_iC : l_oModel.m_vNodes[(size_t)l_iN].m_vChildren) {
                    if (m_vAnimated[(size_t)l_iN]) m_vAnimated[(size_t)l_iC] = true;
                    l_vStack.push_back(l_iC);
                }
            }
        }
    l_oW.m_vNodeBody.assign(l_nNn, -1);
}

void cPhysicsWorld::sImpl::f_MakeBodies(const cPose& l_oPose) {
    sImpl& l_oW = *this;
    const sModel& l_oModel = *m_pModel;
    const sPhysics& l_oPh = l_oModel.m_oPhysics;
    const size_t l_nNn = l_oModel.m_vNodes.size();
    for (size_t l_nB = 0; l_nB < l_nNn; l_nB++) {
        const sNodePhysics& l_oNp = l_oPh.m_vNodes[l_nB];
        if (!l_oNp.m_bHasMotion) continue;
        const sTRS l_oBody = f_Decompose(l_oPose.f_World((int)l_nB));
        const glm::mat4 l_mat4BodyInv = glm::inverse(f_Rt(l_oBody.m_v3T, l_oBody.m_qR));
        const bool l_bIsAnimated = m_vAnimated[l_nB];
        const bool l_bKinematic = l_oNp.m_bKinematic || l_oNp.m_fMass == 0.0f || l_bIsAnimated;
        JPH::StaticCompoundShapeSettings l_oCompound;
        int l_iParts = 0, l_iMaterial = -1, l_iFilterIndex = -1;
        JPH::RefConst<JPH::Shape> l_oSingle;
        glm::vec3 l_v3SingleT(0.0f);
        glm::quat l_qSingleR(1.0f, 0.0f, 0.0f, 0.0f);
        for (size_t l_nC = 0; l_nC < l_nNn; l_nC++) {
            const sNodePhysics& l_oCp = l_oPh.m_vNodes[l_nC];
            if (!l_oCp.m_bHasCollider || l_oW.f_MotionOwner((int)l_nC) != (int)l_nB) continue;
            const sTRS l_oRel = f_Decompose(l_mat4BodyInv * l_oPose.f_World((int)l_nC));
            JPH::RefConst<JPH::Shape> l_oShape = l_oW.f_MakeShape(l_oCp.m_oCollider, l_oRel.m_v3S, true, !l_bKinematic, "physics, " + l_oW.f_NodeName((int)l_nC));
            if (!l_oShape) continue;
            if (l_iMaterial < 0) l_iMaterial = l_oCp.m_iMaterial;
            if (l_iFilterIndex < 0) l_iFilterIndex = l_oCp.m_iFilter;
            l_oCompound.AddShape(f_J(l_oRel.m_v3T), f_J(l_oRel.m_qR), l_oShape);
            l_oSingle = l_oShape;
            l_v3SingleT = l_oRel.m_v3T;
            l_qSingleR = l_oRel.m_qR;
            l_iParts++;
        }
        if (l_iParts == 0) {
            l_oW.m_vWarnings.push_back("physics, " + l_oW.f_NodeName((int)l_nB) + ": a body with no collider (skipped)");
            continue;
        }
        JPH::RefConst<JPH::Shape> l_oShape;
        if (l_iParts == 1 && glm::length(l_v3SingleT) < 1e-6f && std::abs(std::abs(l_qSingleR.w) - 1.0f) < 1e-6f) l_oShape = l_oSingle;
        else if (l_iParts == 1) l_oShape = JPH::RotatedTranslatedShapeSettings(f_J(l_v3SingleT), f_J(l_qSingleR), l_oSingle).Create().Get();
        else l_oShape = l_oCompound.Create().Get();
        if (l_oNp.m_bHasCenterOfMass) {
            const JPH::Vec3 l_oOffset = f_J(l_oNp.m_v3CenterOfMass * l_oBody.m_v3S) - l_oShape->GetCenterOfMass();
            l_oShape = JPH::OffsetCenterOfMassShapeSettings(l_oOffset, l_oShape).Create().Get();
        }
        JPH::BodyCreationSettings l_oBs(l_oShape, f_J(l_oBody.m_v3T), f_J(l_oBody.m_qR), l_bKinematic ? JPH::EMotionType::Kinematic : JPH::EMotionType::Dynamic,
                                     Layers::g_u16Moving);
        f_ApplyMaterial(l_oBs, l_iMaterial);
        l_oBs.mGravityFactor = l_oNp.m_fGravityFactor;
        l_oBs.mLinearVelocity = f_J(l_oBody.m_qR * l_oNp.m_v3LinearVelocity);
        l_oBs.mAngularVelocity = f_J(l_oBody.m_qR * l_oNp.m_v3AngularVelocity);
        l_oBs.mAllowSleeping = true;
        if (!l_bKinematic && l_oNp.m_fMass > 0.0f) {
            l_oBs.mMassPropertiesOverride.mMass = l_oNp.m_fMass;
            if (l_oNp.m_bHasInertia) {
                glm::vec3 l_v3D = l_oNp.m_v3InertiaDiagonal;
                for (int l_iK = 0; l_iK < 3; l_iK++)
                    if (l_v3D[l_iK] <= 0.0f) l_v3D[l_iK] = 1.0e6f * l_oNp.m_fMass;   // 0 = "infinite": no rotation about it
                const JPH::Mat44 l_oR = JPH::Mat44::sRotation(f_J(l_oNp.m_qInertiaOrientation));
                l_oBs.mMassPropertiesOverride.mInertia = l_oR * JPH::Mat44::sScale(f_J(l_v3D)) * l_oR.Transposed();
                l_oBs.mOverrideMassProperties = JPH::EOverrideMassProperties::MassAndInertiaProvided;
            } else {
                l_oBs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
            }
        }
        sSlot l_oSlot;
        l_oSlot.m_iNode = (int)l_nB;
        l_oSlot.m_eKind = l_bKinematic ? eKind::Kinematic : eKind::Dynamic;
        l_oSlot.m_bAnimated = l_bIsAnimated;
        l_oSlot.m_bWriteBack = !l_bIsAnimated;
        l_oSlot.m_iFilter = l_iFilterIndex;
        l_oSlot.m_v3WorldScale = l_oBody.m_v3S;
        const int l_iIndex = l_oW.f_AddBody(l_oBs, l_oSlot);
        if (l_iIndex >= 0) l_oW.m_vNodeBody[l_nB] = l_iIndex;
    }
}

void cPhysicsWorld::sImpl::f_MakeStaticColliders(const cPose& l_oPose) {
    sImpl& l_oW = *this;
    const sModel& l_oModel = *m_pModel;
    const sPhysics& l_oPh = l_oModel.m_oPhysics;
    const size_t l_nNn = l_oModel.m_vNodes.size();
    for (size_t l_nC = 0; l_nC < l_nNn; l_nC++) {
        const sNodePhysics& l_oCp = l_oPh.m_vNodes[l_nC];
        if (!l_oCp.m_bHasCollider || l_oW.f_MotionOwner((int)l_nC) >= 0) continue;
        const sTRS l_oT = f_Decompose(l_oPose.f_World((int)l_nC));
        const bool l_bMoving = m_vAnimated[l_nC];
        JPH::RefConst<JPH::Shape> l_oShape = l_oW.f_MakeShape(l_oCp.m_oCollider, l_oT.m_v3S, l_bMoving, false, "physics, " + l_oW.f_NodeName((int)l_nC));
        if (!l_oShape) continue;
        JPH::BodyCreationSettings l_oBs(l_oShape, f_J(l_oT.m_v3T), f_J(l_oT.m_qR), l_bMoving ? JPH::EMotionType::Kinematic : JPH::EMotionType::Static,
                                     l_bMoving ? Layers::g_u16Moving : Layers::g_u16Static);
        f_ApplyMaterial(l_oBs, l_oCp.m_iMaterial);
        sSlot l_oSlot;
        l_oSlot.m_iNode = (int)l_nC;
        l_oSlot.m_eKind = l_bMoving ? eKind::Kinematic : eKind::Static;
        l_oSlot.m_bAnimated = l_bMoving;
        l_oSlot.m_iFilter = l_oCp.m_iFilter;
        l_oSlot.m_v3WorldScale = l_oT.m_v3S;
        const int l_iIndex = l_oW.f_AddBody(l_oBs, l_oSlot);
        if (l_iIndex >= 0) l_oW.m_vNodeBody[l_nC] = l_iIndex;
    }
}

void cPhysicsWorld::sImpl::f_MakeTriggers(const cPose& l_oPose) {
    sImpl& l_oW = *this;
    const sModel& l_oModel = *m_pModel;
    const sPhysics& l_oPh = l_oModel.m_oPhysics;
    const size_t l_nNn = l_oModel.m_vNodes.size();
    for (size_t l_nT = 0; l_nT < l_nNn; l_nT++) {
        const sNodePhysics& l_oTp = l_oPh.m_vNodes[l_nT];
        if (!l_oTp.m_bHasTrigger || !l_oTp.m_oTrigger.f_Valid()) continue;
        int l_iReport = (int)l_nT;   // a part of a compound trigger reports the compound's node
        for (int l_iA = l_oModel.m_vNodes[l_nT].m_iParent; l_iA >= 0; l_iA = l_oModel.m_vNodes[(size_t)l_iA].m_iParent) {
            const auto& l_vTn = l_oPh.m_vNodes[(size_t)l_iA].m_vTriggerNodes;
            if (std::find(l_vTn.begin(), l_vTn.end(), (int)l_nT) != l_vTn.end()) { l_iReport = l_iA; break; }
        }
        const sTRS l_oTw = f_Decompose(l_oPose.f_World((int)l_nT));
        const int l_iOwner = l_oW.f_MotionOwner((int)l_nT);
        const bool l_bMoving = l_iOwner >= 0 || m_vAnimated[l_nT];
        JPH::RefConst<JPH::Shape> l_oShape = l_oW.f_MakeShape(l_oTp.m_oTrigger, l_oTw.m_v3S, l_bMoving, false, "physics, trigger " + l_oW.f_NodeName((int)l_nT));
        if (!l_oShape) continue;
        JPH::BodyCreationSettings l_oBs(l_oShape, f_J(l_oTw.m_v3T), f_J(l_oTw.m_qR), l_bMoving ? JPH::EMotionType::Kinematic : JPH::EMotionType::Static,
                                     Layers::g_u16Moving);
        l_oBs.mIsSensor = true;
        l_oBs.mCollideKinematicVsNonDynamic = true;
        sSlot l_oSlot;
        l_oSlot.m_iNode = (int)l_nT;
        l_oSlot.m_eKind = eKind::Trigger;
        l_oSlot.m_iReport = l_iReport;
        l_oSlot.m_iFilter = l_oTp.m_iTriggerFilter;
        l_oSlot.m_bAnimated = l_iOwner < 0 && m_vAnimated[l_nT];
        if (l_iOwner >= 0 && l_oW.m_vNodeBody[(size_t)l_iOwner] >= 0) {
            l_oSlot.m_iFollow = l_oW.m_vNodeBody[(size_t)l_iOwner];
            const sTRS l_oOw = f_Decompose(l_oPose.f_World(l_iOwner));
            l_oSlot.m_mat4FollowRel = glm::inverse(f_Rt(l_oOw.m_v3T, l_oOw.m_qR)) * f_Rt(l_oTw.m_v3T, l_oTw.m_qR);
        }
        l_oW.f_AddBody(l_oBs, l_oSlot);
    }
}

void cPhysicsWorld::sImpl::f_MakeJoints(const cPose& l_oPose) {
    sImpl& l_oW = *this;
    const sModel& l_oModel = *m_pModel;
    const sPhysics& l_oPh = l_oModel.m_oPhysics;
    const size_t l_nNn = l_oModel.m_vNodes.size();
    auto l_fnBodyOf = [&](int l_iN) {
        for (; l_iN >= 0; l_iN = l_oModel.m_vNodes[(size_t)l_iN].m_iParent)
            if (l_oW.m_vNodeBody[(size_t)l_iN] >= 0) return l_oW.m_vNodeBody[(size_t)l_iN];
        return -1;
    };
    using Axis = JPH::SixDOFConstraintSettings::EAxis;
    for (size_t l_nJ = 0; l_nJ < l_nNn; l_nJ++) {
        const sNodePhysics& l_oJp = l_oPh.m_vNodes[l_nJ];
        if (!l_oJp.m_bHasJoint) continue;
        const int l_iSa = l_fnBodyOf((int)l_nJ), l_iSb = l_fnBodyOf(l_oJp.m_iConnectedNode);
        const std::string l_strWhere = "physics, joint on " + l_oW.f_NodeName((int)l_nJ);
        if (l_iSa == l_iSb) { l_oW.m_vWarnings.push_back(l_strWhere + ": both ends are the same body (skipped)"); continue; }
        const sTRS l_oFa = f_Decompose(l_oPose.f_World((int)l_nJ)), l_oFb = f_Decompose(l_oPose.f_World(l_oJp.m_iConnectedNode));
        JPH::SixDOFConstraintSettings l_oS;
        l_oS.mSpace = JPH::EConstraintSpace::WorldSpace;
        l_oS.mPosition1 = f_J(l_oFa.m_v3T);
        l_oS.mAxisX1 = f_J(l_oFa.m_qR * glm::vec3(1, 0, 0));
        l_oS.mAxisY1 = f_J(l_oFa.m_qR * glm::vec3(0, 1, 0));
        l_oS.mPosition2 = f_J(l_oFb.m_v3T);
        l_oS.mAxisX2 = f_J(l_oFb.m_qR * glm::vec3(1, 0, 0));
        l_oS.mAxisY2 = f_J(l_oFb.m_qR * glm::vec3(0, 1, 0));
        l_oS.mSwingType = JPH::ESwingType::Pyramid;
        for (int l_iA = 0; l_iA < (int)Axis::Num; l_iA++) l_oS.MakeFreeAxis((Axis)l_iA);
        const sPhysicsJoint& l_oDef = l_oPh.m_vJoints[(size_t)l_oJp.m_iJoint];
        for (const sPhysicsJointLimit& l_oL : l_oDef.m_vLimits) {
            if (!l_oL.m_bHasMin && !l_oL.m_bHasMax) continue;
            auto l_fnLimit = [&](int l_iAxisIndex, bool l_bAngular) {
                const Axis l_eAx = (Axis)((l_bAngular ? (int)Axis::RotationX : (int)Axis::TranslationX) + std::clamp(l_iAxisIndex, 0, 2));
                float l_fLo = l_oL.m_bHasMin ? l_oL.m_fMin : -FLT_MAX, l_fHi = l_oL.m_bHasMax ? l_oL.m_fMax : FLT_MAX;
                if (l_bAngular) {
                    const float l_fCap = l_eAx == Axis::RotationX ? JPH::JPH_PI : 0.999f * JPH::JPH_PI;
                    l_fLo = std::clamp(l_fLo, -l_fCap, l_fCap);
                    l_fHi = std::clamp(l_fHi, -l_fCap, l_fCap);
                }
                if (l_fLo == 0.0f && l_fHi == 0.0f && (l_bAngular || l_oL.m_fStiffness < 0.0f)) l_oS.MakeFixedAxis(l_eAx);
                else l_oS.SetLimitedAxis(l_eAx, l_fLo, l_fHi);
                if (!l_bAngular && l_oL.m_fStiffness >= 0.0f)
                    l_oS.mLimitsSpringSettings[(int)l_eAx] = JPH::SpringSettings(JPH::ESpringMode::StiffnessAndDamping, l_oL.m_fStiffness, l_oL.m_fDamping);
            };
            for (int l_iA : l_oL.m_vLinearAxes) l_fnLimit(l_iA, false);
            for (int l_iA : l_oL.m_vAngularAxes) l_fnLimit(l_iA, true);
        }
        struct sMotor { Axis m_eAxis; JPH::EMotorState m_eState; };
        std::vector<sMotor> l_vMotors;
        glm::vec3 l_v3LinPos(0.0f), l_v3LinVel(0.0f), l_v3AngPos(0.0f), l_v3AngVel(0.0f);
        for (const sPhysicsJointDrive& l_oD : l_oDef.m_vDrives) {
            const Axis l_eAx = (Axis)((l_oD.m_bAngular ? (int)Axis::RotationX : (int)Axis::TranslationX) + l_oD.m_iAxis);
            JPH::MotorSettings& l_oMs = l_oS.mMotorSettings[(int)l_eAx];
            l_oMs.mSpringSettings = JPH::SpringSettings(l_oD.m_bAcceleration ? JPH::ESpringMode::MassNormalizedStiffnessAndDamping
                                                                    : JPH::ESpringMode::StiffnessAndDamping,
                                                     std::max(0.0f, l_oD.m_fStiffness), std::max(0.0f, l_oD.m_fDamping));
            if (l_oD.m_fMaxForce >= 0.0f) {
                if (l_oD.m_bAngular) l_oMs.SetTorqueLimit(l_oD.m_fMaxForce);
                else l_oMs.SetForceLimit(l_oD.m_fMaxForce);
            }
            const bool l_bPosition = l_oD.m_bHasPositionTarget && l_oD.m_fStiffness > 0.0f;
            const bool l_bVelocity = !l_bPosition && (l_oD.m_bHasVelocityTarget || l_oD.m_fDamping > 0.0f);
            if (!l_bPosition && !l_bVelocity) continue;
            l_vMotors.push_back({l_eAx, l_bPosition ? JPH::EMotorState::Position : JPH::EMotorState::Velocity});
            glm::vec3& l_v3Target = l_oD.m_bAngular ? (l_bPosition ? l_v3AngPos : l_v3AngVel) : (l_bPosition ? l_v3LinPos : l_v3LinVel);
            l_v3Target[l_oD.m_iAxis] = l_bPosition ? l_oD.m_fPositionTarget : l_oD.m_fVelocityTarget;
        }
        JPH::BodyInterface& l_oBi = l_oW.m_upSystem->GetBodyInterface();
        const JPH::BodyID l_oIa = l_iSa >= 0 ? l_oW.m_vSlots[(size_t)l_iSa].m_oId : JPH::BodyID(), l_oIb = l_iSb >= 0 ? l_oW.m_vSlots[(size_t)l_iSb].m_oId : JPH::BodyID();
        JPH::TwoBodyConstraint* l_pC = l_oBi.CreateConstraint(&l_oS, l_oIa, l_oIb);
        if (!l_pC) { l_oW.m_vWarnings.push_back(l_strWhere + ": could not be created"); continue; }
        auto* l_pSix = static_cast<JPH::SixDOFConstraint*>(l_pC);
        for (const sMotor& l_oM : l_vMotors) l_pSix->SetMotorState(l_oM.m_eAxis, l_oM.m_eState);
        l_pSix->SetTargetPositionCS(f_J(l_v3LinPos));
        l_pSix->SetTargetVelocityCS(f_J(l_v3LinVel));
        l_pSix->SetTargetAngularVelocityCS(f_J(l_v3AngVel));
        l_pSix->SetTargetOrientationCS(JPH::Quat::sEulerAngles(f_J(l_v3AngPos)));
        l_oW.m_upSystem->AddConstraint(l_pC);
        l_oW.m_vConstraints.push_back(l_pC);
        if (!l_oJp.m_bEnableCollision && l_iSa >= 0 && l_iSb >= 0)
            l_oW.m_setNoCollide.insert({(JPH::uint32)std::min(l_iSa, l_iSb), (JPH::uint32)std::max(l_iSa, l_iSb)});
        if (!l_oIa.IsInvalid()) l_oBi.ActivateBody(l_oIa);
        if (!l_oIb.IsInvalid()) l_oBi.ActivateBody(l_oIb);
    }
}

bool cPhysicsWorld::f_Build(const sModel& l_oModel, const cPose& l_oPose, std::string* l_pError) {
    f_Clear();
    if (!l_oModel.m_oPhysics.f_Any()) {
        if (l_pError) *l_pError = "the model has no KHR_physics_rigid_bodies data";
        return false;
    }
    f_InitJolt();
    sImpl& l_oW = *m_upImpl;
    l_oW.m_pModel = &l_oModel;

    l_oW.f_MakeSystem();
    l_oW.f_OrderNodes();
    l_oW.f_MakeBodies(l_oPose);
    l_oW.f_MakeStaticColliders(l_oPose);
    l_oW.f_MakeTriggers(l_oPose);
    l_oW.f_MakeJoints(l_oPose);
    l_oW.m_upSystem->OptimizeBroadPhase();
    return true;
}

}  // namespace toms::gltf
