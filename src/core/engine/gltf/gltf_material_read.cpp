// gltf_material_read.cpp -- a glTF file's textures and materials.
#include "gltf_read.h"

#include <glm/gtc/type_ptr.hpp>

namespace toms::gltf {

namespace {

sTextureRef f_TextureRef(const cgltf_data* l_pD, const cgltf_texture_view& l_oV) {
    sTextureRef l_oR;
    l_oR.m_iTexture = f_IndexOf(l_oV.texture, l_pD->textures);
    l_oR.m_iUvSet = (int)l_oV.texcoord;
    if (l_oV.has_transform) {
        l_oR.m_v2Offset = {l_oV.transform.offset[0], l_oV.transform.offset[1]};
        l_oR.m_v2Scale = {l_oV.transform.scale[0], l_oV.transform.scale[1]};
        l_oR.m_fRotation = l_oV.transform.rotation;
        if (l_oV.transform.has_texcoord) l_oR.m_iUvSet = (int)l_oV.transform.texcoord;
    }
    return l_oR;
}

}  // namespace

void f_ReadTextures(const cgltf_data* l_pD, sModel& l_oM) {
    l_oM.m_vTextures.resize(l_pD->textures_count);
    for (size_t l_nI = 0; l_nI < l_pD->textures_count; l_nI++) {
        const cgltf_texture& l_oT = l_pD->textures[l_nI];
        sTexture& l_oO = l_oM.m_vTextures[l_nI];
        l_oO.m_iImage = f_IndexOf(l_oT.image, l_pD->images);
        if (const cgltf_sampler* l_pS = l_oT.sampler) {
            l_oO.m_bRepeatS = (int)l_pS->wrap_s == 10497;
            l_oO.m_bRepeatT = (int)l_pS->wrap_t == 10497;
            l_oO.m_bMirrorS = (int)l_pS->wrap_s == 33648;
            l_oO.m_bMirrorT = (int)l_pS->wrap_t == 33648;
            l_oO.m_bNearest = (int)l_pS->mag_filter == 9728;
        }
    }
}

void f_ReadMaterials(const cgltf_data* l_pD, sModel& l_oM) {
    l_oM.m_vMaterials.resize(l_pD->materials_count);
    for (size_t l_nI = 0; l_nI < l_pD->materials_count; l_nI++) {
        const cgltf_material& l_oS = l_pD->materials[l_nI];
        sMaterial& l_oO = l_oM.m_vMaterials[l_nI];
        l_oO.m_strName = l_oS.name ? l_oS.name : "";
        if (l_oS.has_pbr_metallic_roughness) {
            const auto& l_oPbr = l_oS.pbr_metallic_roughness;
            l_oO.m_v4BaseColor = glm::make_vec4(l_oPbr.base_color_factor);
            l_oO.m_fMetallic = l_oPbr.metallic_factor;
            l_oO.m_fRoughness = l_oPbr.roughness_factor;
            l_oO.m_oBaseColorTex = f_TextureRef(l_pD, l_oPbr.base_color_texture);
            l_oO.m_oMetalRoughTex = f_TextureRef(l_pD, l_oPbr.metallic_roughness_texture);
        } else if (l_oS.has_pbr_specular_glossiness) {   // older files: diffuse as base colour, no metal
            const auto& l_oSg = l_oS.pbr_specular_glossiness;
            l_oO.m_v4BaseColor = glm::make_vec4(l_oSg.diffuse_factor);
            l_oO.m_fMetallic = 0.0f;
            l_oO.m_fRoughness = 1.0f - l_oSg.glossiness_factor;
            l_oO.m_oBaseColorTex = f_TextureRef(l_pD, l_oSg.diffuse_texture);
        }
        l_oO.m_oNormalTex = f_TextureRef(l_pD, l_oS.normal_texture);
        l_oO.m_fNormalScale = l_oS.normal_texture.texture ? l_oS.normal_texture.scale : 1.0f;
        l_oO.m_oOcclusionTex = f_TextureRef(l_pD, l_oS.occlusion_texture);
        l_oO.m_fOcclusionStrength = l_oS.occlusion_texture.texture ? l_oS.occlusion_texture.scale : 1.0f;
        l_oO.m_oEmissiveTex = f_TextureRef(l_pD, l_oS.emissive_texture);
        l_oO.m_v3Emissive = glm::make_vec3(l_oS.emissive_factor) * (l_oS.has_emissive_strength ? l_oS.emissive_strength.emissive_strength : 1.0f);
        l_oO.m_eAlphaMode = l_oS.alpha_mode == cgltf_alpha_mode_mask ? eAlphaMode::Mask
                    : l_oS.alpha_mode == cgltf_alpha_mode_blend ? eAlphaMode::Blend : eAlphaMode::Opaque;
        l_oO.m_fAlphaCutoff = l_oS.alpha_cutoff;
        l_oO.m_bDoubleSided = l_oS.double_sided;
        l_oO.m_bUnlit = l_oS.unlit;
        if (l_oS.has_transmission) l_oO.m_fTransmission = l_oS.transmission.transmission_factor;
        if (l_oS.has_volume) l_oO.m_v3AttenuationColor = glm::make_vec3(l_oS.volume.attenuation_color);
        if (l_oS.has_specular) {
            l_oO.m_fSpecular = l_oS.specular.specular_factor;
            l_oO.m_v3SpecularColor = glm::make_vec3(l_oS.specular.specular_color_factor);
            l_oO.m_oSpecularTex = f_TextureRef(l_pD, l_oS.specular.specular_texture);
            l_oO.m_oSpecularColorTex = f_TextureRef(l_pD, l_oS.specular.specular_color_texture);
        }
        if (l_oS.has_ior) l_oO.m_fIor = l_oS.ior.ior;
        for (const sTextureRef* l_pR : {&l_oO.m_oBaseColorTex, &l_oO.m_oEmissiveTex, &l_oO.m_oSpecularColorTex})   // colour data: sRGB
            if (l_pR->f_Valid()) l_oM.m_vTextures[(size_t)l_pR->m_iTexture].m_bSrgb = true;
    }
}

}  // namespace toms::gltf
