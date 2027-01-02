// stage_models.h -- the 3D models on the graphics card, shared by the 3D stages (the floor's, the fight's, the town's; docs/engine/33_MEMORY.md).
//
// A place's models are held by the stage that shows it; this only knows which are there, so the next place takes those it uses too
// (cBattleStage::f_Request) and the others go. A figure (the hero, a monster, a villager) is put on the card once for all the stages,
// at its first frame, and goes when it was not drawn for as long as the memory keeper says (memory_keeper.h). Made by the host.
#pragma once

#include "gltf_model.h"
#include "gltf_renderer.h"
#include "resource_log.h"

#include <map>
#include <memory>
#include <string>
#include <utility>

namespace toms::next {

struct sStageModel {
    gltf::sModel m_oModel;
    gltf::cPose m_oPose;
    std::shared_ptr<cGltfRenderer::sGpuModel> m_spGpu;
    toms::res::cResourceMark m_oMark;   // its part in the RAM (on the card: the sGpuModel's own)
    void f_Name(const std::string& l_strKey);   // just read: named by its key, and marked
    void f_DropPictures();                      // the card has them: a town's are hundreds of MB
};

class cStageModels {
public:
    using Models = std::map<std::string, std::shared_ptr<sStageModel>>;

    // ---- the places' models, by file (never changed once they are on the card)
    std::shared_ptr<sStageModel> f_Find(const std::string& l_strFile) const;   // null: no stage has it
    void f_Remember(const std::string& l_strFile, const std::shared_ptr<sStageModel>& l_spM) { m_mapPlaces[l_strFile] = l_spM; }

    // ---- the figures. Null: its model cannot be uploaded
    cGltfRenderer::sGpuModel* f_Figure(const std::shared_ptr<const gltf::sModel>& l_spModel, int l_iSmooth, cGltfRenderer& l_oRen);
    // Those not drawn for l_dIdleS seconds, and those whose model is gone; how many. Call it once a second.
    int f_ReleaseIdle(double l_dNowS, double l_dIdleS);
    int f_Figures() const { return (int)m_mapFigures.size(); }

private:
    struct sFigure {
        std::weak_ptr<const gltf::sModel> m_wpModel;   // (its owner is the actor or the actors' files: the RAM's own rule)
        std::shared_ptr<cGltfRenderer::sGpuModel> m_spGpu;
        double m_dUsedS = 0.0;
        bool m_bDrawn = true;                          // since the last f_ReleaseIdle
    };
    std::map<std::string, std::weak_ptr<sStageModel>> m_mapPlaces;
    std::map<std::pair<const gltf::sModel*, int>, sFigure> m_mapFigures;   // by model and how much it is rounded
};

}  // namespace toms::next
