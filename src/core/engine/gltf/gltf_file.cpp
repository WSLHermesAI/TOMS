// gltf_file.cpp -- opening a .gltf / .glb (cgltf): the file, its buffers and pictures, then each part's reader.
#define CGLTF_IMPLEMENTATION
#include "gltf_read.h"

#include "image_decode.h"
#include "packed_model.h"
#include "vfs.h"

#include <cstdlib>
#include <cstring>
#include <filesystem>

namespace toms::gltf {

namespace {

// The extensions we draw. Anything else the file uses is "ignored" (still loads), unless required.
const char* const g_arrSupported[] = {"KHR_materials_unlit", "KHR_texture_transform", "KHR_materials_emissive_strength",
                                  "KHR_mesh_quantization", "EXT_mesh_gpu_instancing", "KHR_materials_pbrSpecularGlossiness",
                                  "KHR_materials_transmission", "KHR_materials_volume", "KHR_lights_punctual",
                                  "KHR_materials_specular", "KHR_materials_ior",
                                  "KHR_implicit_shapes", "KHR_physics_rigid_bodies"};
bool f_Supported(const std::string& l_strE) {
    for (const char* l_pszS : g_arrSupported)
        if (l_strE == l_pszS) return true;
    return false;
}

std::vector<uint8_t> f_DecodeBase64(const char* l_pszS, size_t l_nLen) {
    auto l_fnVal = [](char l_cC) -> int {
        if (l_cC >= 'A' && l_cC <= 'Z') return l_cC - 'A';
        if (l_cC >= 'a' && l_cC <= 'z') return l_cC - 'a' + 26;
        if (l_cC >= '0' && l_cC <= '9') return l_cC - '0' + 52;
        if (l_cC == '+' || l_cC == '-') return 62;
        if (l_cC == '/' || l_cC == '_') return 63;
        return -1;
    };
    std::vector<uint8_t> l_vOut;
    l_vOut.reserve(l_nLen * 3 / 4);
    int l_iBuf = 0, l_iBits = 0;
    for (size_t l_nI = 0; l_nI < l_nLen; l_nI++) {
        const int l_iV = l_fnVal(l_pszS[l_nI]);
        if (l_iV < 0) continue;   // '=' padding, whitespace
        l_iBuf = (l_iBuf << 6) | l_iV;
        l_iBits += 6;
        if (l_iBits >= 8) {
            l_iBits -= 8;
            l_vOut.push_back(uint8_t((l_iBuf >> l_iBits) & 0xff));
        }
    }
    return l_vOut;
}

// Read through vfs.h: paths are UTF-8 (a name like "Unicode❤♻Test.glb" opens on Windows too), and the web's small
// download keeps a picture under another name, which only the vfs knows (docs/engine/32).
bool f_ReadFile(const std::string& l_strPath, std::vector<uint8_t>& l_vOut) {
    std::string l_strBytes;
    if (!f_VfsReadAll(l_strPath, l_strBytes)) return false;
    l_vOut.assign(l_strBytes.begin(), l_strBytes.end());
    return true;
}

// cgltf's own file reads (the .gltf / .glb, external .bin buffers) through readFile, for the same reason.
cgltf_result f_CgltfRead(const cgltf_memory_options*, const cgltf_file_options*, const char* l_pszPath, cgltf_size* l_pSize, void** l_pData) {
    std::vector<uint8_t> l_vBytes;
    if (!l_pszPath || !f_ReadFile(l_pszPath, l_vBytes)) return cgltf_result_file_not_found;
    void* l_pP = std::malloc(l_vBytes.empty() ? 1 : l_vBytes.size());
    if (!l_pP) return cgltf_result_out_of_memory;
    if (!l_vBytes.empty()) std::memcpy(l_pP, l_vBytes.data(), l_vBytes.size());
    *l_pSize = l_vBytes.size();
    *l_pData = l_pP;
    return cgltf_result_success;
}
void f_CgltfRelease(const cgltf_memory_options*, const cgltf_file_options*, void* l_pData) { std::free(l_pData); }

cgltf_options f_CgltfOptions() {
    cgltf_options l_oOpt{};
    l_oOpt.file.read = f_CgltfRead;
    l_oOpt.file.release = f_CgltfRelease;
    return l_oOpt;
}

std::string f_DirOf(const std::string& l_strPath) {
    const size_t l_nS = l_strPath.find_last_of("/\\");
    return l_nS == std::string::npos ? std::string(".") : l_strPath.substr(0, l_nS);
}

}  // namespace

std::vector<float> f_Floats(const cgltf_accessor* l_pA) {
    std::vector<float> l_vOut;
    if (!l_pA) return l_vOut;
    const size_t l_nN = l_pA->count * cgltf_num_components(l_pA->type);
    l_vOut.resize(l_nN);
    cgltf_accessor_unpack_floats(l_pA, l_vOut.data(), l_nN);   // normalized / quantized ints, sparse accessors
    return l_vOut;
}

void f_DecodeImage(const cgltf_image& l_oSrc, const std::string& l_strBaseDir, sImage& l_oOut, std::vector<std::string>& l_vWarnings) {
    l_oOut.m_strName = l_oSrc.name ? l_oSrc.name : "";
    std::vector<uint8_t> l_vBytes;
    if (l_oSrc.buffer_view && l_oSrc.buffer_view->buffer && l_oSrc.buffer_view->buffer->data) {
        const uint8_t* l_pP = (const uint8_t*)l_oSrc.buffer_view->buffer->data + l_oSrc.buffer_view->offset;
        l_vBytes.assign(l_pP, l_pP + l_oSrc.buffer_view->size);
    } else if (l_oSrc.uri && std::strncmp(l_oSrc.uri, "data:", 5) == 0) {
        const char* l_pszComma = std::strchr(l_oSrc.uri, ',');
        if (l_pszComma) l_vBytes = f_DecodeBase64(l_pszComma + 1, std::strlen(l_pszComma + 1));
    } else if (l_oSrc.uri) {
        std::string l_strUri = l_oSrc.uri;
        cgltf_decode_uri(&l_strUri[0]);
        l_strUri.resize(std::strlen(l_strUri.c_str()));
        if (!f_ReadFile(l_strBaseDir + "/" + l_strUri, l_vBytes)) l_vWarnings.push_back("image not found: " + l_strUri);
    }
    if (l_vBytes.empty()) return;
    if (f_IsPackedTexture(l_vBytes.data(), l_vBytes.size())) {   // a picture the graphics chip reads as it is (pack_glb.py)
        std::string l_strKtx, l_strWhy;
        if (!f_UnpackTexture(l_vBytes.data(), l_vBytes.size(), l_strKtx, &l_strWhy)) { l_vWarnings.push_back(l_strWhy); return; }
        l_oOut.m_vGpuFile.assign(l_strKtx.begin(), l_strKtx.end());
        return;
    }
    static constexpr uint8_t l_arrKtx[8] = {0xAB, 'K', 'T', 'X', ' ', '1', '1', 0xBB};   // a .ktx: the same, as a file (tools/stage3d/pack_surfaces.py)
    if (l_vBytes.size() > 64 && std::memcmp(l_vBytes.data(), l_arrKtx, 8) == 0) {
        l_oOut.m_vGpuFile.assign(l_vBytes.begin(), l_vBytes.end());
        if (l_oSrc.uri) l_oOut.m_strFile = std::filesystem::path(l_strBaseDir + "/" + l_oSrc.uri).lexically_normal().generic_string();
        return;
    }
    int l_iW = 0, l_iH = 0;
    unsigned char* l_pPx = f_DecodeImageRgba(l_vBytes.data(), l_vBytes.size(), &l_iW, &l_iH);   // PNG, JPEG, WebP
    if (!l_pPx) {
        l_vWarnings.push_back("image could not be decoded (" + std::string(f_ImageError() ? f_ImageError() : "?") +
                           "): " + (l_oSrc.uri && std::strncmp(l_oSrc.uri, "data:", 5) != 0 ? l_oSrc.uri : l_oOut.m_strName));
        return;
    }
    l_oOut.m_iWidth = l_iW;
    l_oOut.m_iHeight = l_iH;
    l_oOut.m_vRgba.assign(l_pPx, l_pPx + (size_t)l_iW * (size_t)l_iH * 4);
    f_ImageFree(l_pPx);
}

void f_MakeMips(sImage& l_oImg) {
    if (l_oImg.m_iLevels > 1 || l_oImg.m_vRgba.empty() || l_oImg.m_iWidth <= 0 || l_oImg.m_iHeight <= 0) return;
    std::vector<uint8_t>& l_vAll = l_oImg.m_vRgba;
    l_vAll.reserve(l_vAll.size() + l_vAll.size() / 3 + 64);
    size_t l_nFrom = 0;   // where the level above starts
    for (int l_iW = l_oImg.m_iWidth, l_iH = l_oImg.m_iHeight; l_iW > 1 || l_iH > 1; l_oImg.m_iLevels++) {
        const int l_iNw = std::max(1, l_iW / 2), l_iNh = std::max(1, l_iH / 2);
        const size_t l_nTo = l_vAll.size();
        l_vAll.resize(l_nTo + (size_t)l_iNw * (size_t)l_iNh * 4);
        uint8_t* l_pOut = l_vAll.data() + l_nTo;
        for (int l_iY = 0; l_iY < l_iNh; l_iY++) {
            const uint8_t* l_pTop = l_vAll.data() + l_nFrom + (size_t)std::min(l_iH - 1, l_iY * 2) * (size_t)l_iW * 4;
            const uint8_t* l_pLow = l_vAll.data() + l_nFrom + (size_t)std::min(l_iH - 1, l_iY * 2 + 1) * (size_t)l_iW * 4;
            for (int l_iX = 0; l_iX < l_iNw; l_iX++) {
                const size_t l_nL = (size_t)std::min(l_iW - 1, l_iX * 2) * 4, l_nR = (size_t)std::min(l_iW - 1, l_iX * 2 + 1) * 4;
                for (size_t l_nC = 0; l_nC < 4; l_nC++) *l_pOut++ = uint8_t((l_pTop[l_nL + l_nC] + l_pTop[l_nR + l_nC] + l_pLow[l_nL + l_nC] + l_pLow[l_nR + l_nC]) / 4);
            }
        }
        l_nFrom = l_nTo;
        l_iW = l_iNw;
        l_iH = l_iNh;
    }
}

namespace {

bool f_Convert(const cgltf_data* l_pD, const std::string& l_strBaseDir, sModel& l_oM, std::string* l_pError) {
    l_oM.m_strGenerator = l_pD->asset.generator ? l_pD->asset.generator : "";
    for (size_t l_nI = 0; l_nI < l_pD->extensions_used_count; l_nI++) {
        const std::string l_strE = l_pD->extensions_used[l_nI];
        l_oM.m_vExtensionsUsed.push_back(l_strE);
        if (!f_Supported(l_strE)) l_oM.m_vIgnoredExtensions.push_back(l_strE);
    }
    for (size_t l_nI = 0; l_nI < l_pD->extensions_required_count; l_nI++) {
        const std::string l_strE = l_pD->extensions_required[l_nI];
        if (!f_Supported(l_strE)) {
            if (l_pError) *l_pError = "the file requires the extension " + l_strE + ", which this engine cannot read yet "
                               "(re-export without it, e.g. gltf-transform: no Draco / meshopt / KTX2)";
            return false;
        }
    }

    l_oM.m_vImages.resize(l_pD->images_count);
    for (size_t l_nI = 0; l_nI < l_pD->images_count; l_nI++) f_DecodeImage(l_pD->images[l_nI], l_strBaseDir, l_oM.m_vImages[l_nI], l_oM.m_vWarnings);
    f_ReadTextures(l_pD, l_oM);
    f_ReadMaterials(l_pD, l_oM);
    f_ReadMeshes(l_pD, l_oM);
    f_ReadNodes(l_pD, l_oM);
    f_ReadCameras(l_pD, l_oM);
    f_ReadLights(l_pD, l_oM);
    f_ReadSkins(l_pD, l_oM);
    f_ReadAnimations(l_pD, l_oM);
    f_ReadScenes(l_pD, l_oM);
    f_ReadPhysics(l_pD, l_oM);   // KHR_physics_rigid_bodies + KHR_implicit_shapes (after the meshes and nodes)
    return true;
}

bool f_Finish(cgltf_result l_eR, cgltf_data* l_pD, const cgltf_options& l_oOpt, const std::string& l_strGltfPath, const std::string& l_strBaseDir,
            sModel& l_oOut, std::string* l_pError) {
    if (l_eR != cgltf_result_success) {
        if (l_pError) *l_pError = "not a valid glTF file (cgltf error " + std::to_string((int)l_eR) + ")";
        return false;
    }
    l_eR = cgltf_load_buffers(&l_oOpt, l_pD, l_strGltfPath.c_str());
    if (l_eR != cgltf_result_success) {
        cgltf_free(l_pD);
        if (l_pError) *l_pError = "a buffer (.bin) could not be loaded (cgltf error " + std::to_string((int)l_eR) + ")";
        return false;
    }
    if (cgltf_validate(l_pD) != cgltf_result_success) {
        cgltf_free(l_pD);
        if (l_pError) *l_pError = "the file does not validate (an accessor or buffer is out of range)";
        return false;
    }
    l_oOut = sModel();
    l_oOut.m_strPath = l_strGltfPath;
    const bool l_bOk = f_Convert(l_pD, l_strBaseDir, l_oOut, l_pError);
    cgltf_free(l_pD);
    return l_bOk;
}

}  // namespace

bool f_LoadModel(const std::string& l_strPath, sModel& l_oOut, std::string* l_pError) {
    std::vector<uint8_t> l_vFile;
    if (f_ReadFile(l_strPath, l_vFile) && f_IsPackedModel(l_vFile.data(), l_vFile.size())) {
        const bool l_bOk = f_LoadModelFromMemory(l_vFile.data(), l_vFile.size(), f_DirOf(l_strPath), l_oOut, l_pError);
        l_oOut.m_strPath = l_strPath;
        return l_bOk;
    }
    cgltf_options l_oOpt = f_CgltfOptions();
    cgltf_data* l_pD = nullptr;
    const cgltf_result l_eR = cgltf_parse_file(&l_oOpt, l_strPath.c_str(), &l_pD);
    if (l_eR == cgltf_result_file_not_found || l_eR == cgltf_result_io_error) {
        if (l_pError) *l_pError = "cannot open " + l_strPath;
        return false;
    }
    return f_Finish(l_eR, l_pD, l_oOpt, l_strPath, f_DirOf(l_strPath), l_oOut, l_pError);
}

bool f_LoadModelFromMemory(const void* l_pData, size_t l_nSize, const std::string& l_strBaseDir, sModel& l_oOut, std::string* l_pError) {
    std::vector<uint8_t> l_vGlb;
    if (f_IsPackedModel(l_pData, l_nSize)) {   // the web's packed copy
        if (!f_UnpackModel(l_pData, l_nSize, l_vGlb, l_pError)) return false;
        l_pData = l_vGlb.data();
        l_nSize = l_vGlb.size();
    }
    cgltf_options l_oOpt = f_CgltfOptions();
    cgltf_data* l_pD = nullptr;
    const cgltf_result l_eR = cgltf_parse(&l_oOpt, l_pData, l_nSize, &l_pD);
    return f_Finish(l_eR, l_pD, l_oOpt, l_strBaseDir + "/model.gltf", l_strBaseDir, l_oOut, l_pError);
}

}  // namespace toms::gltf
