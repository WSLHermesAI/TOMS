// stage_models.cpp -- see stage_models.h.
#include "stage_models.h"

#include <chrono>
#include <cstdio>

namespace toms::next {

void sStageModel::f_Name(const std::string& l_strKey) {
    const size_t l_nMade = l_strKey.find(":{");   // a floor made from its data: the key is all of it
    m_oModel.m_strPath = l_nMade != std::string::npos ? "(made: " + l_strKey.substr(0, l_nMade) + ")" : l_strKey.find('/') == std::string::npos ? "(made: " + l_strKey + ")" : l_strKey;
    m_oMark.f_Set(m_oModel.m_strPath, toms::res::eMemoryPlace::Ram, m_oModel.f_Bytes());
}

void sStageModel::f_DropPictures() {
    for (gltf::sImage& l_oImg : m_oModel.m_vImages) std::vector<uint8_t>().swap(l_oImg.m_vRgba);
    m_oMark.f_Resize(m_oModel.f_Bytes());
}

std::shared_ptr<sStageModel> cStageModels::f_Find(const std::string& l_strFile) const {
    const auto l_itM = m_mapPlaces.find(l_strFile);
    return l_itM == m_mapPlaces.end() ? nullptr : l_itM->second.lock();
}

cGltfRenderer::sGpuModel* cStageModels::f_Figure(const std::shared_ptr<const gltf::sModel>& l_spModel, int l_iSmooth, cGltfRenderer& l_oRen) {
    sFigure& l_oF = m_mapFigures[{l_spModel.get(), l_iSmooth}];
    if (!l_oF.m_spGpu || l_oF.m_wpModel.lock() != l_spModel) {   // (another model may have got a gone one's address)
        const auto l_oT0 = std::chrono::steady_clock::now();
        l_oF.m_wpModel = l_spModel;
        l_oF.m_spGpu = l_oRen.f_Upload(*l_spModel, l_iSmooth);
        std::fprintf(stderr, "[battle3d] a figure to the GPU, smooth %d: %.1f ms\n", l_iSmooth,
                     std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - l_oT0).count());
    }
    l_oF.m_bDrawn = true;
    return l_oF.m_spGpu.get();
}

int cStageModels::f_ReleaseIdle(double l_dNowS, double l_dIdleS) {
    int l_iGone = 0;
    for (auto l_itF = m_mapFigures.begin(); l_itF != m_mapFigures.end();) {
        sFigure& l_oF = l_itF->second;
        if (l_oF.m_bDrawn) l_oF.m_dUsedS = l_dNowS;
        const bool l_bGo = l_oF.m_wpModel.expired() || (!l_oF.m_bDrawn && l_dNowS - l_oF.m_dUsedS >= l_dIdleS);
        l_oF.m_bDrawn = false;
        if (l_bGo) { l_itF = m_mapFigures.erase(l_itF); l_iGone++; }
        else ++l_itF;
    }
    for (auto l_itM = m_mapPlaces.begin(); l_itM != m_mapPlaces.end();) l_itM = l_itM->second.expired() ? m_mapPlaces.erase(l_itM) : std::next(l_itM);
    return l_iGone;
}

}  // namespace toms::next
