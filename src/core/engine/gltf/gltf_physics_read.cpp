// gltf_physics_read.cpp -- physics: KHR_implicit_shapes + KHR_physics_rigid_bodies (cgltf keeps them as raw JSON).
#include "gltf_read.h"

#include <json.hpp>

#include <algorithm>

namespace toms::gltf {

namespace {

nlohmann::json f_ExtensionJson(const cgltf_extension* l_pExt, size_t l_nCount, const char* l_pszName) {
    for (size_t l_nI = 0; l_nI < l_nCount; l_nI++)
        if (l_pExt[l_nI].name && std::strcmp(l_pExt[l_nI].name, l_pszName) == 0 && l_pExt[l_nI].data)
            return nlohmann::json::parse(l_pExt[l_nI].data, nullptr, false);
    return nlohmann::json();
}

glm::vec3 f_Vec3Of(const nlohmann::json& l_jJ, const char* l_pszKey, glm::vec3 l_v3Def) {
    if (!l_jJ.contains(l_pszKey) || !l_jJ[l_pszKey].is_array() || l_jJ[l_pszKey].size() < 3) return l_v3Def;
    return {l_jJ[l_pszKey][0].get<float>(), l_jJ[l_pszKey][1].get<float>(), l_jJ[l_pszKey][2].get<float>()};
}

ePhysicsCombine f_CombineOf(const nlohmann::json& l_jJ, const char* l_pszKey) {
    const std::string l_strV = l_jJ.value(l_pszKey, std::string());
    return l_strV == "average" ? ePhysicsCombine::Average : l_strV == "minimum" ? ePhysicsCombine::Minimum
         : l_strV == "maximum" ? ePhysicsCombine::Maximum : l_strV == "multiply" ? ePhysicsCombine::Multiply : ePhysicsCombine::Unset;
}

std::vector<std::string> f_StringsOf(const nlohmann::json& l_jJ, const char* l_pszKey) {
    std::vector<std::string> l_vOut;
    if (l_jJ.contains(l_pszKey) && l_jJ[l_pszKey].is_array())
        for (const auto& l_jV : l_jJ[l_pszKey]) if (l_jV.is_string()) l_vOut.push_back(l_jV.get<std::string>());
    return l_vOut;
}

std::vector<int> f_IntsOf(const nlohmann::json& l_jJ, const char* l_pszKey) {
    std::vector<int> l_vOut;
    if (l_jJ.contains(l_pszKey) && l_jJ[l_pszKey].is_array())
        for (const auto& l_jV : l_jJ[l_pszKey]) if (l_jV.is_number_integer()) l_vOut.push_back(l_jV.get<int>());
    return l_vOut;
}

sPhysicsGeometry f_GeometryOf(const nlohmann::json& l_jJ) {
    sPhysicsGeometry l_oG;
    if (!l_jJ.is_object()) return l_oG;
    l_oG.m_iShape = l_jJ.value("shape", -1);
    l_oG.m_iMesh = l_jJ.value("mesh", -1);
    l_oG.m_bConvexHull = l_jJ.value("convexHull", false);
    return l_oG;
}

// Reads the two extensions into m.physics. Indices are checked here, so the simulation can trust them.
}  // namespace

void f_ReadPhysics(const cgltf_data* l_pD, sModel& l_oM) {
    const nlohmann::json l_jShapes = f_ExtensionJson(l_pD->data_extensions, l_pD->data_extensions_count, "KHR_implicit_shapes");
    const nlohmann::json l_jDoc = f_ExtensionJson(l_pD->data_extensions, l_pD->data_extensions_count, "KHR_physics_rigid_bodies");
    sPhysics& l_oPh = l_oM.m_oPhysics;
    if (l_jShapes.is_object() && l_jShapes.contains("shapes") && l_jShapes["shapes"].is_array())
        for (const auto& l_jJ : l_jShapes["shapes"]) {
            sPhysicsShape l_oS;
            const std::string l_strType = l_jJ.value("type", std::string());
            const nlohmann::json l_jBody = l_jJ.contains(l_strType) ? l_jJ[l_strType] : nlohmann::json::object();
            if (l_strType == "sphere") { l_oS.m_eType = sPhysicsShape::eType::Sphere; l_oS.m_fRadius = l_jBody.value("radius", 0.5f); }
            else if (l_strType == "box") { l_oS.m_eType = sPhysicsShape::eType::Box; l_oS.m_v3Size = f_Vec3Of(l_jBody, "size", glm::vec3(1.0f)); }
            else if (l_strType == "capsule" || l_strType == "cylinder") {
                l_oS.m_eType = l_strType == "capsule" ? sPhysicsShape::eType::Capsule : sPhysicsShape::eType::Cylinder;
                l_oS.m_fHeight = l_jBody.value("height", 0.5f);
                l_oS.m_fRadiusTop = l_jBody.value("radiusTop", 0.25f);
                l_oS.m_fRadiusBottom = l_jBody.value("radiusBottom", 0.25f);
            } else if (l_strType == "plane") {
                l_oS.m_eType = sPhysicsShape::eType::Plane;
                l_oS.m_fSizeX = l_jBody.value("sizeX", 0.0f);
                l_oS.m_fSizeZ = l_jBody.value("sizeZ", 0.0f);
                l_oS.m_bDoubleSided = l_jBody.value("doubleSided", false);
            } else {
                l_oM.m_vWarnings.push_back("physics: unknown implicit shape type '" + l_strType + "' (read as a 1 m box)");
            }
            l_oPh.m_vShapes.push_back(l_oS);
        }
    if (l_jDoc.is_object()) {
        if (l_jDoc.contains("physicsMaterials") && l_jDoc["physicsMaterials"].is_array())
            for (const auto& l_jJ : l_jDoc["physicsMaterials"]) {
                sPhysicsMaterial l_oPm;
                l_oPm.m_fStaticFriction = l_jJ.value("staticFriction", 0.6f);
                l_oPm.m_fDynamicFriction = l_jJ.value("dynamicFriction", 0.6f);
                l_oPm.m_fRestitution = l_jJ.value("restitution", 0.0f);
                l_oPm.m_eFrictionCombine = f_CombineOf(l_jJ, "frictionCombine");
                l_oPm.m_eRestitutionCombine = f_CombineOf(l_jJ, "restitutionCombine");
                l_oPh.m_vMaterials.push_back(l_oPm);
            }
        if (l_jDoc.contains("collisionFilters") && l_jDoc["collisionFilters"].is_array())
            for (const auto& l_jJ : l_jDoc["collisionFilters"]) {
                sPhysicsFilter l_oF;
                l_oF.m_vSystems = f_StringsOf(l_jJ, "collisionSystems");
                l_oF.m_vCollideWith = f_StringsOf(l_jJ, "collideWithSystems");
                l_oF.m_vNotCollideWith = f_StringsOf(l_jJ, "notCollideWithSystems");
                l_oPh.m_vFilters.push_back(l_oF);
            }
        if (l_jDoc.contains("physicsJoints") && l_jDoc["physicsJoints"].is_array())
            for (const auto& l_jJ : l_jDoc["physicsJoints"]) {
                sPhysicsJoint l_oPj;
                if (l_jJ.contains("limits") && l_jJ["limits"].is_array())
                    for (const auto& l_jL : l_jJ["limits"]) {
                        sPhysicsJointLimit l_oO;
                        l_oO.m_vLinearAxes = f_IntsOf(l_jL, "linearAxes");
                        l_oO.m_vAngularAxes = f_IntsOf(l_jL, "angularAxes");
                        l_oO.m_bHasMin = l_jL.contains("min");
                        l_oO.m_bHasMax = l_jL.contains("max");
                        l_oO.m_fMin = l_jL.value("min", 0.0f);
                        l_oO.m_fMax = l_jL.value("max", 0.0f);
                        l_oO.m_fStiffness = l_jL.contains("stiffness") ? l_jL.value("stiffness", 0.0f) : -1.0f;
                        l_oO.m_fDamping = l_jL.value("damping", 0.0f);
                        l_oPj.m_vLimits.push_back(l_oO);
                    }
                if (l_jJ.contains("drives") && l_jJ["drives"].is_array())
                    for (const auto& l_jDr : l_jJ["drives"]) {
                        sPhysicsJointDrive l_oO;
                        l_oO.m_bAngular = l_jDr.value("type", std::string()) == "angular";
                        l_oO.m_bAcceleration = l_jDr.value("mode", std::string()) == "acceleration";
                        l_oO.m_iAxis = std::clamp(l_jDr.value("axis", 0), 0, 2);
                        l_oO.m_fMaxForce = l_jDr.contains("maxForce") ? l_jDr.value("maxForce", 0.0f) : -1.0f;
                        l_oO.m_bHasPositionTarget = l_jDr.contains("positionTarget");
                        l_oO.m_bHasVelocityTarget = l_jDr.contains("velocityTarget");
                        l_oO.m_fPositionTarget = l_jDr.value("positionTarget", 0.0f);
                        l_oO.m_fVelocityTarget = l_jDr.value("velocityTarget", 0.0f);
                        l_oO.m_fStiffness = l_jDr.value("stiffness", 0.0f);
                        l_oO.m_fDamping = l_jDr.value("damping", 0.0f);
                        l_oPj.m_vDrives.push_back(l_oO);
                    }
                l_oPh.m_vJoints.push_back(l_oPj);
            }
    }
    bool l_bAnyNode = false;
    std::vector<sNodePhysics> l_vNodes(l_pD->nodes_count);
    auto l_fnCheckGeometry = [&](sPhysicsGeometry& l_oG, const std::string& l_strWhere) {
        if (l_oG.m_iShape >= (int)l_oPh.m_vShapes.size()) { l_oM.m_vWarnings.push_back(l_strWhere + ": shape " + std::to_string(l_oG.m_iShape) + " does not exist"); l_oG.m_iShape = -1; }
        if (l_oG.m_iMesh >= (int)l_oM.m_vMeshes.size()) { l_oM.m_vWarnings.push_back(l_strWhere + ": mesh " + std::to_string(l_oG.m_iMesh) + " does not exist"); l_oG.m_iMesh = -1; }
    };
    for (size_t l_nI = 0; l_nI < l_pD->nodes_count; l_nI++) {
        const nlohmann::json l_jJ = f_ExtensionJson(l_pD->nodes[l_nI].extensions, l_pD->nodes[l_nI].extensions_count, "KHR_physics_rigid_bodies");
        if (!l_jJ.is_object()) continue;
        l_bAnyNode = true;
        sNodePhysics& l_oN = l_vNodes[l_nI];
        const std::string l_strWhere = "physics, node '" + l_oM.m_vNodes[l_nI].m_strName + "'";
        if (l_jJ.contains("motion") && l_jJ["motion"].is_object()) {
            const auto& l_jMo = l_jJ["motion"];
            l_oN.m_bHasMotion = true;
            l_oN.m_bKinematic = l_jMo.value("isKinematic", false);
            l_oN.m_fMass = l_jMo.contains("mass") ? l_jMo.value("mass", 1.0f) : -1.0f;
            l_oN.m_bHasCenterOfMass = l_jMo.contains("centerOfMass");
            l_oN.m_v3CenterOfMass = f_Vec3Of(l_jMo, "centerOfMass", glm::vec3(0.0f));
            l_oN.m_bHasInertia = l_jMo.contains("inertiaDiagonal");
            l_oN.m_v3InertiaDiagonal = f_Vec3Of(l_jMo, "inertiaDiagonal", glm::vec3(0.0f));
            if (l_jMo.contains("inertiaOrientation") && l_jMo["inertiaOrientation"].is_array() && l_jMo["inertiaOrientation"].size() == 4) {
                const auto& l_jQ = l_jMo["inertiaOrientation"];
                l_oN.m_qInertiaOrientation = glm::normalize(glm::quat(l_jQ[3].get<float>(), l_jQ[0].get<float>(), l_jQ[1].get<float>(), l_jQ[2].get<float>()));
            }
            l_oN.m_v3LinearVelocity = f_Vec3Of(l_jMo, "linearVelocity", glm::vec3(0.0f));
            l_oN.m_v3AngularVelocity = f_Vec3Of(l_jMo, "angularVelocity", glm::vec3(0.0f));
            l_oN.m_fGravityFactor = l_jMo.value("gravityFactor", 1.0f);
        }
        if (l_jJ.contains("collider") && l_jJ["collider"].is_object()) {
            const auto& l_jC = l_jJ["collider"];
            l_oN.m_oCollider = f_GeometryOf(l_jC.value("geometry", nlohmann::json::object()));
            l_fnCheckGeometry(l_oN.m_oCollider, l_strWhere);
            l_oN.m_bHasCollider = l_oN.m_oCollider.f_Valid();
            l_oN.m_iMaterial = l_jC.value("physicsMaterial", -1);
            l_oN.m_iFilter = l_jC.value("collisionFilter", -1);
            if (l_oN.m_iMaterial >= (int)l_oPh.m_vMaterials.size()) l_oN.m_iMaterial = -1;
            if (l_oN.m_iFilter >= (int)l_oPh.m_vFilters.size()) l_oN.m_iFilter = -1;
        }
        if (l_jJ.contains("trigger") && l_jJ["trigger"].is_object()) {
            const auto& l_jT = l_jJ["trigger"];
            l_oN.m_oTrigger = f_GeometryOf(l_jT.value("geometry", nlohmann::json::object()));
            l_fnCheckGeometry(l_oN.m_oTrigger, l_strWhere);
            for (int l_iK : f_IntsOf(l_jT, "nodes")) if (l_iK >= 0 && l_iK < (int)l_pD->nodes_count) l_oN.m_vTriggerNodes.push_back(l_iK);
            l_oN.m_bHasTrigger = l_oN.m_oTrigger.f_Valid() || !l_oN.m_vTriggerNodes.empty();
            l_oN.m_iTriggerFilter = l_jT.value("collisionFilter", -1);
            if (l_oN.m_iTriggerFilter >= (int)l_oPh.m_vFilters.size()) l_oN.m_iTriggerFilter = -1;
        }
        if (l_jJ.contains("joint") && l_jJ["joint"].is_object()) {
            const auto& l_jJo = l_jJ["joint"];
            l_oN.m_iConnectedNode = l_jJo.value("connectedNode", -1);
            l_oN.m_iJoint = l_jJo.value("joint", -1);
            l_oN.m_bEnableCollision = l_jJo.value("enableCollision", false);
            l_oN.m_bHasJoint = l_oN.m_iConnectedNode >= 0 && l_oN.m_iConnectedNode < (int)l_pD->nodes_count && l_oN.m_iJoint >= 0 && l_oN.m_iJoint < (int)l_oPh.m_vJoints.size();
            if (!l_oN.m_bHasJoint) l_oM.m_vWarnings.push_back(l_strWhere + ": a joint with a bad connectedNode or joint index (ignored)");
        }
    }
    if (l_bAnyNode) l_oPh.m_vNodes = std::move(l_vNodes);
}

}  // namespace toms::gltf
