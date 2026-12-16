// gltf_scene_read.cpp -- a glTF file's nodes, cameras, lights, skins, animations and scenes.
#include "gltf_read.h"

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>

namespace toms::gltf {

void f_ReadNodes(const cgltf_data* l_pD, sModel& l_oM) {
    l_oM.m_vNodes.resize(l_pD->nodes_count);
    for (size_t l_nI = 0; l_nI < l_pD->nodes_count; l_nI++) {
        const cgltf_node& l_oS = l_pD->nodes[l_nI];
        sNode& l_oO = l_oM.m_vNodes[l_nI];
        l_oO.m_strName = l_oS.name ? l_oS.name : "";
        l_oO.m_iParent = f_IndexOf(l_oS.parent, l_pD->nodes);
        for (size_t l_nC = 0; l_nC < l_oS.children_count; l_nC++) l_oO.m_vChildren.push_back(f_IndexOf(l_oS.children[l_nC], l_pD->nodes));
        if (l_oS.has_matrix) {   // decompose: animations and the editor work on T, R, S
            glm::mat4 l_mat4Mt = glm::make_mat4(l_oS.matrix);
            l_oO.m_v3Translation = glm::vec3(l_mat4Mt[3]);
            glm::vec3 l_v3Sc(glm::length(glm::vec3(l_mat4Mt[0])), glm::length(glm::vec3(l_mat4Mt[1])), glm::length(glm::vec3(l_mat4Mt[2])));
            if (glm::determinant(glm::mat3(l_mat4Mt)) < 0) l_v3Sc.x = -l_v3Sc.x;   // mirrored
            l_oO.m_v3Scale = l_v3Sc;
            glm::mat3 l_mat3Rm(glm::vec3(l_mat4Mt[0]) / (l_v3Sc.x != 0 ? l_v3Sc.x : 1.0f), glm::vec3(l_mat4Mt[1]) / (l_v3Sc.y != 0 ? l_v3Sc.y : 1.0f),
                         glm::vec3(l_mat4Mt[2]) / (l_v3Sc.z != 0 ? l_v3Sc.z : 1.0f));
            l_oO.m_qRotation = glm::normalize(glm::quat_cast(l_mat3Rm));
        } else {
            if (l_oS.has_translation) l_oO.m_v3Translation = glm::make_vec3(l_oS.translation);
            if (l_oS.has_rotation) l_oO.m_qRotation = glm::normalize(glm::quat(l_oS.rotation[3], l_oS.rotation[0], l_oS.rotation[1], l_oS.rotation[2]));
            if (l_oS.has_scale) l_oO.m_v3Scale = glm::make_vec3(l_oS.scale);
        }
        l_oO.m_iMesh = f_IndexOf(l_oS.mesh, l_pD->meshes);
        l_oO.m_iSkin = f_IndexOf(l_oS.skin, l_pD->skins);
        l_oO.m_vWeights.assign(l_oS.weights, l_oS.weights + l_oS.weights_count);
        if (l_oS.has_mesh_gpu_instancing) {
            std::vector<glm::vec3> l_vT, l_vSc;
            std::vector<glm::vec4> l_vR;
            size_t l_nCount = 0;
            for (size_t l_nA = 0; l_nA < l_oS.mesh_gpu_instancing.attributes_count; l_nA++) {
                const cgltf_attribute& l_oAt = l_oS.mesh_gpu_instancing.attributes[l_nA];
                const std::string l_strName = l_oAt.name ? l_oAt.name : "";
                if (l_strName == "TRANSLATION") l_vT = f_Vectors<glm::vec3>(l_oAt.data, 3);
                else if (l_strName == "ROTATION") l_vR = f_Vectors<glm::vec4>(l_oAt.data, 4);
                else if (l_strName == "SCALE") l_vSc = f_Vectors<glm::vec3>(l_oAt.data, 3, 1.0f);
                if (l_oAt.data) l_nCount = std::max(l_nCount, (size_t)l_oAt.data->count);
            }
            for (size_t l_nK = 0; l_nK < l_nCount; l_nK++) {
                const glm::vec3 l_v3Tt = l_nK < l_vT.size() ? l_vT[l_nK] : glm::vec3(0.0f);
                const glm::quat l_qRr = l_nK < l_vR.size() ? glm::normalize(glm::quat(l_vR[l_nK].w, l_vR[l_nK].x, l_vR[l_nK].y, l_vR[l_nK].z)) : glm::quat(1, 0, 0, 0);
                const glm::vec3 l_v3Ss = l_nK < l_vSc.size() ? l_vSc[l_nK] : glm::vec3(1.0f);
                l_oO.m_vInstances.push_back(f_ComposeTRS(l_v3Tt, l_qRr, l_v3Ss));
            }
        }
    }
}

// Unnamed cameras take their node's name, else the nearest named parent's.
void f_ReadCameras(const cgltf_data* l_pD, sModel& l_oM) {
    l_oM.m_vCameras.resize(l_pD->cameras_count);
    for (size_t l_nI = 0; l_nI < l_pD->cameras_count; l_nI++) {
        const cgltf_camera& l_oS = l_pD->cameras[l_nI];
        sCamera& l_oO = l_oM.m_vCameras[l_nI];
        l_oO.m_strName = l_oS.name ? l_oS.name : "";
        if (l_oS.type == cgltf_camera_type_orthographic) {
            l_oO.m_bPerspective = false;
            l_oO.m_fXmag = l_oS.data.orthographic.xmag;
            l_oO.m_fYmag = l_oS.data.orthographic.ymag;
            l_oO.m_fZnear = l_oS.data.orthographic.znear;
            l_oO.m_fZfar = l_oS.data.orthographic.zfar;
        } else {
            l_oO.m_fYfov = l_oS.data.perspective.yfov;
            l_oO.m_fAspectRatio = l_oS.data.perspective.has_aspect_ratio ? l_oS.data.perspective.aspect_ratio : 0.0f;
            l_oO.m_fZnear = l_oS.data.perspective.znear;
            l_oO.m_fZfar = l_oS.data.perspective.has_zfar ? l_oS.data.perspective.zfar : 0.0f;
        }
    }
    for (size_t l_nI = 0; l_nI < l_pD->nodes_count; l_nI++) {
        const int l_iCam = f_IndexOf(l_pD->nodes[l_nI].camera, l_pD->cameras);
        l_oM.m_vNodes[l_nI].m_iCamera = l_iCam;
        if (l_iCam < 0 || !l_oM.m_vCameras[(size_t)l_iCam].m_strName.empty()) continue;
        for (const cgltf_node* l_pN = &l_pD->nodes[l_nI]; l_pN; l_pN = l_pN->parent)
            if (l_pN->name && *l_pN->name) {
                l_oM.m_vCameras[(size_t)l_iCam].m_strName = l_pN->name;
                break;
            }
    }
}

// KHR_lights_punctual
void f_ReadLights(const cgltf_data* l_pD, sModel& l_oM) {
    l_oM.m_vLights.resize(l_pD->lights_count);
    for (size_t l_nI = 0; l_nI < l_pD->lights_count; l_nI++) {
        const cgltf_light& l_oS = l_pD->lights[l_nI];
        sLight& l_oO = l_oM.m_vLights[l_nI];
        l_oO.m_strName = l_oS.name ? l_oS.name : "";
        l_oO.m_eType = l_oS.type == cgltf_light_type_directional ? sLight::eType::Directional
               : l_oS.type == cgltf_light_type_spot ? sLight::eType::Spot : sLight::eType::Point;
        l_oO.m_v3Color = glm::make_vec3(l_oS.color);
        l_oO.m_fIntensity = l_oS.intensity;
        l_oO.m_fRange = l_oS.range;
        l_oO.m_fInnerCone = l_oS.spot_inner_cone_angle;
        l_oO.m_fOuterCone = l_oS.spot_outer_cone_angle > 0 ? l_oS.spot_outer_cone_angle : l_oO.m_fOuterCone;
    }
    for (size_t l_nI = 0; l_nI < l_pD->nodes_count; l_nI++) l_oM.m_vNodes[l_nI].m_iLight = f_IndexOf(l_pD->nodes[l_nI].light, l_pD->lights);
}

void f_ReadSkins(const cgltf_data* l_pD, sModel& l_oM) {
    l_oM.m_vSkins.resize(l_pD->skins_count);
    for (size_t l_nI = 0; l_nI < l_pD->skins_count; l_nI++) {
        const cgltf_skin& l_oS = l_pD->skins[l_nI];
        sSkin& l_oO = l_oM.m_vSkins[l_nI];
        l_oO.m_strName = l_oS.name ? l_oS.name : "";
        for (size_t l_nJ = 0; l_nJ < l_oS.joints_count; l_nJ++) l_oO.m_vJoints.push_back(f_IndexOf(l_oS.joints[l_nJ], l_pD->nodes));
        l_oO.m_vInverseBind.assign(l_oO.m_vJoints.size(), glm::mat4(1.0f));
        if (l_oS.inverse_bind_matrices) {
            const std::vector<float> l_vF = f_Floats(l_oS.inverse_bind_matrices);
            for (size_t l_nJ = 0; l_nJ < l_oO.m_vJoints.size() && (l_nJ + 1) * 16 <= l_vF.size(); l_nJ++) l_oO.m_vInverseBind[l_nJ] = glm::make_mat4(&l_vF[l_nJ * 16]);
        }
        if ((int)l_oO.m_vJoints.size() > g_iMaxJoints)
            l_oM.m_vWarnings.push_back("skin '" + l_oO.m_strName + "' has " + std::to_string(l_oO.m_vJoints.size()) + " joints; only " +
                                 std::to_string(g_iMaxJoints) + " are animated");
    }
}

void f_ReadAnimations(const cgltf_data* l_pD, sModel& l_oM) {
    l_oM.m_vAnimations.resize(l_pD->animations_count);
    for (size_t l_nI = 0; l_nI < l_pD->animations_count; l_nI++) {
        const cgltf_animation& l_oS = l_pD->animations[l_nI];
        sAnimation& l_oO = l_oM.m_vAnimations[l_nI];
        l_oO.m_strName = l_oS.name ? l_oS.name : "animation " + std::to_string(l_nI);
        l_oO.m_vSamplers.resize(l_oS.samplers_count);
        for (size_t l_nK = 0; l_nK < l_oS.samplers_count; l_nK++) {
            const cgltf_animation_sampler& l_oSs = l_oS.samplers[l_nK];
            sSampler& l_oSo = l_oO.m_vSamplers[l_nK];
            l_oSo.m_vInput = f_Floats(l_oSs.input);
            l_oSo.m_vOutput = f_Floats(l_oSs.output);
            l_oSo.m_eInterpolation = l_oSs.interpolation == cgltf_interpolation_type_step ? eInterpolation::Step
                             : l_oSs.interpolation == cgltf_interpolation_type_cubic_spline ? eInterpolation::CubicSpline
                                                                                         : eInterpolation::Linear;
            const size_t l_nKeys = l_oSo.m_vInput.size();
            const size_t l_nPer = l_oSo.m_eInterpolation == eInterpolation::CubicSpline ? 3 : 1;
            l_oSo.m_iComponents = l_nKeys ? int(l_oSo.m_vOutput.size() / (l_nKeys * l_nPer)) : 0;
            if (!l_oSo.m_vInput.empty()) l_oO.m_fDuration = std::max(l_oO.m_fDuration, l_oSo.m_vInput.back());
        }
        for (size_t l_nK = 0; l_nK < l_oS.channels_count; l_nK++) {
            const cgltf_animation_channel& l_oC = l_oS.channels[l_nK];
            if (!l_oC.target_node || !l_oC.sampler) continue;
            sChannel l_oCo;
            l_oCo.m_iSampler = f_IndexOf(l_oC.sampler, l_oS.samplers);
            l_oCo.m_iNode = f_IndexOf(l_oC.target_node, l_pD->nodes);
            switch (l_oC.target_path) {
            case cgltf_animation_path_type_translation: l_oCo.m_ePath = ePath::Translation; break;
            case cgltf_animation_path_type_rotation: l_oCo.m_ePath = ePath::Rotation; break;
            case cgltf_animation_path_type_scale: l_oCo.m_ePath = ePath::Scale; break;
            case cgltf_animation_path_type_weights: l_oCo.m_ePath = ePath::Weights; break;
            default: continue;
            }
            l_oO.m_vChannels.push_back(l_oCo);
        }
    }
}

// A file without a scene: one of every root node.
void f_ReadScenes(const cgltf_data* l_pD, sModel& l_oM) {
    for (size_t l_nI = 0; l_nI < l_pD->scenes_count; l_nI++) {
        sScene l_oSc;
        l_oSc.m_strName = l_pD->scenes[l_nI].name ? l_pD->scenes[l_nI].name : "";
        for (size_t l_nK = 0; l_nK < l_pD->scenes[l_nI].nodes_count; l_nK++) l_oSc.m_vRoots.push_back(f_IndexOf(l_pD->scenes[l_nI].nodes[l_nK], l_pD->nodes));
        l_oM.m_vScenes.push_back(l_oSc);
    }
    if (l_oM.m_vScenes.empty()) {
        sScene l_oSc;
        for (size_t l_nI = 0; l_nI < l_oM.m_vNodes.size(); l_nI++)
            if (l_oM.m_vNodes[l_nI].m_iParent < 0) l_oSc.m_vRoots.push_back((int)l_nI);
        l_oM.m_vScenes.push_back(l_oSc);
    }
    l_oM.m_iScene = l_pD->scene ? f_IndexOf(l_pD->scene, l_pD->scenes) : 0;
}

}  // namespace toms::gltf
