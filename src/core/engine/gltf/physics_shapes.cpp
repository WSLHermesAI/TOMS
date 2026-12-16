// physics_shapes.cpp -- a glTF physics geometry as a Jolt shape: the implicit shapes, a triangle mesh, its convex hull.
#include "physics_world.h"

#include <Jolt/Geometry/Plane.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/PlaneShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/TaperedCapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/TaperedCylinderShape.h>

#include <algorithm>
#include <cmath>

namespace toms::gltf {

JPH::RefConst<JPH::Shape> cPhysicsWorld::sImpl::f_MeshShape(int l_iMesh, const glm::vec3& l_v3Scale, bool l_bHull, const std::string& l_strWhere) {
    JPH::VertexList l_oVerts;
    JPH::IndexedTriangleList l_oTris;
    JPH::Array<JPH::Vec3> l_oPoints;
    for (const sPrimitive& l_oP : m_pModel->m_vMeshes[(size_t)l_iMesh].m_vPrimitives) {
        if (l_oP.m_eTopology != eTopology::Triangles) continue;
        const JPH::uint32 l_uBase = (JPH::uint32)l_oVerts.size();
        for (const glm::vec3& l_v3V : l_oP.m_vPosition) {
            const glm::vec3 l_v3S = l_v3V * l_v3Scale;
            l_oVerts.push_back(JPH::Float3(l_v3S.x, l_v3S.y, l_v3S.z));
            l_oPoints.push_back(f_J(l_v3S));
        }
        for (size_t l_nI = 0; l_nI + 2 < l_oP.m_vIndices.size(); l_nI += 3)
            l_oTris.push_back(JPH::IndexedTriangle(l_uBase + l_oP.m_vIndices[l_nI], l_uBase + l_oP.m_vIndices[l_nI + 1], l_uBase + l_oP.m_vIndices[l_nI + 2]));
    }
    if (l_oPoints.empty()) { m_vWarnings.push_back(l_strWhere + ": the mesh has no triangles"); return nullptr; }
    JPH::ShapeSettings::ShapeResult l_oR;
    if (l_bHull) l_oR = JPH::ConvexHullShapeSettings(l_oPoints, 0.0f).Create();
    else l_oR = JPH::MeshShapeSettings(std::move(l_oVerts), std::move(l_oTris)).Create();
    if (l_oR.HasError()) { m_vWarnings.push_back(l_strWhere + ": " + std::string(l_oR.GetError().c_str())); return nullptr; }
    return l_oR.Get();
}

// A geometry at a (collider-relative) scale. `moving`: no infinite plane or triangle mesh (Jolt simulates
// those only when static or kinematic); `dynamic`: a mesh becomes its hull.
JPH::RefConst<JPH::Shape> cPhysicsWorld::sImpl::f_MakeShape(const sPhysicsGeometry& l_oG, const glm::vec3& l_v3Scale, bool l_bMoving, bool l_bDynamic,
                                    const std::string& l_strWhere) {
    const glm::vec3 l_v3S = glm::abs(l_v3Scale);
    if (l_oG.m_iMesh >= 0) {
        bool l_bHull = l_oG.m_bConvexHull;
        if (!l_bHull && l_bDynamic) {
            m_vWarnings.push_back(l_strWhere + ": a dynamic body cannot use a triangle mesh; its convex hull is used");
            l_bHull = true;
        }
        return f_MeshShape(l_oG.m_iMesh, l_v3Scale, l_bHull, l_strWhere);
    }
    if (l_oG.m_iShape < 0) return nullptr;
    const sPhysicsShape& l_oSh = m_pModel->m_oPhysics.m_vShapes[(size_t)l_oG.m_iShape];
    JPH::ShapeSettings::ShapeResult l_oR;
    switch (l_oSh.m_eType) {
    case sPhysicsShape::eType::Sphere:
        l_oR = JPH::SphereShapeSettings(std::max(1e-4f, l_oSh.m_fRadius * std::max({l_v3S.x, l_v3S.y, l_v3S.z}))).Create();
        break;
    case sPhysicsShape::eType::Box: {
        const glm::vec3 l_v3H = glm::max(l_oSh.m_v3Size * l_v3S * 0.5f, glm::vec3(1e-4f));
        const float l_fConvex = std::min(JPH::cDefaultConvexRadius, 0.5f * std::min({l_v3H.x, l_v3H.y, l_v3H.z}));
        l_oR = JPH::BoxShapeSettings(f_J(l_v3H), l_fConvex).Create();
        break;
    }
    case sPhysicsShape::eType::Capsule: {
        const float l_fHalf = std::max(1e-4f, 0.5f * l_oSh.m_fHeight * l_v3S.y), l_fRs = std::max(l_v3S.x, l_v3S.z);
        const float l_fTop = std::max(1e-4f, l_oSh.m_fRadiusTop * l_fRs), l_fBottom = std::max(1e-4f, l_oSh.m_fRadiusBottom * l_fRs);
        if (std::abs(l_fTop - l_fBottom) < 1e-5f) l_oR = JPH::CapsuleShapeSettings(l_fHalf, l_fTop).Create();
        else {
            l_oR = JPH::TaperedCapsuleShapeSettings(l_fHalf, l_fTop, l_fBottom).Create();
            if (l_oR.HasError()) {
                m_vWarnings.push_back(l_strWhere + ": this tapered capsule is not valid for Jolt (" + std::string(l_oR.GetError().c_str()) +
                                   "); a capsule of the larger radius is used");
                l_oR = JPH::CapsuleShapeSettings(l_fHalf, std::max(l_fTop, l_fBottom)).Create();
            }
        }
        break;
    }
    case sPhysicsShape::eType::Cylinder: {
        const float l_fHalf = std::max(1e-4f, 0.5f * l_oSh.m_fHeight * l_v3S.y), l_fRs = std::max(l_v3S.x, l_v3S.z);
        const float l_fTop = l_oSh.m_fRadiusTop * l_fRs, l_fBottom = l_oSh.m_fRadiusBottom * l_fRs;
        const float l_fConvex = std::min(JPH::cDefaultConvexRadius, 0.5f * std::min(l_fHalf, std::max(l_fTop, l_fBottom)));
        if (std::abs(l_fTop - l_fBottom) < 1e-5f) l_oR = JPH::CylinderShapeSettings(l_fHalf, std::max(1e-4f, l_fTop), l_fConvex).Create();
        else l_oR = JPH::TaperedCylinderShapeSettings(l_fHalf, l_fTop, l_fBottom, std::min(l_fConvex, 0.5f * std::min(l_fTop, l_fBottom))).Create();
        break;
    }
    case sPhysicsShape::eType::Plane: {
        const bool l_bInfinite = l_oSh.m_fSizeX <= 0.0f || l_oSh.m_fSizeZ <= 0.0f;
        if (l_bInfinite && !l_bMoving) {
            l_oR = JPH::PlaneShapeSettings(JPH::Plane(JPH::Vec3::sAxisY(), 0.0f), nullptr, 1000.0f).Create();
        } else {
            // A sized (or moving) plane: a 10 cm slab whose top face is the plane.
            const float l_fHx = 0.5f * (l_oSh.m_fSizeX > 0.0f ? l_oSh.m_fSizeX * l_v3S.x : 1000.0f), l_fHz = 0.5f * (l_oSh.m_fSizeZ > 0.0f ? l_oSh.m_fSizeZ * l_v3S.z : 1000.0f);
            JPH::RefConst<JPH::Shape> l_oSlab = JPH::BoxShapeSettings(JPH::Vec3(l_fHx, 0.05f, l_fHz), 0.01f).Create().Get();
            l_oR = JPH::RotatedTranslatedShapeSettings(JPH::Vec3(0.0f, -0.05f, 0.0f), JPH::Quat::sIdentity(), l_oSlab).Create();
        }
        break;
    }
    }
    if (l_oR.HasError()) { m_vWarnings.push_back(l_strWhere + ": " + std::string(l_oR.GetError().c_str())); return nullptr; }
    return l_oR.Get();
}

}  // namespace toms::gltf
