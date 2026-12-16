// anim_draw_parts.h -- what drawing a clip is made of inside, for the .cpp files in this folder only (anim_player.h is what
// everyone else includes): the effects around its subtrees, the shared caches of its skinned nodes.
#pragma once
#include "anim_player.h"

#include <memory>
#include <utility>
#include <vector>

namespace toms::anim {

// The shared cache of a clip's skinned nodes, by clip and atlas set (anim_skin.cpp). fresh: a new one replaces it.
std::shared_ptr<sSkinRigCache> f_SharedRigs(const sClip* l_pClip, const sAtlasSet* l_pAtlases, bool l_bFresh);

// Effects around subtrees: before pose j, the afterimages and layers of every node whose subtree starts at j (outer
// nodes first); after pose j, the layers whose subtree ends there (inner first). A subtree's poses are contiguous
// (NodePose::first / end), so its layer holds exactly it.
struct sEffectWalk {
    const sClip& m_oClip;
    const std::vector<sNodePose>& m_vPoses;
    bool m_bAny = false;
    std::vector<size_t> m_vNodes;      // poses with an effect or a trail that shows, by first pose, outer first
    size_t m_nNext = 0;
    std::vector<uint32_t> m_vOpen;     // the open layers' ends

    sEffectWalk(const sClip& l_oC, const std::vector<sNodePose>& l_vP, bool l_bEffects);
    void f_Before(size_t l_nJ, const sAtlasSet& l_oAtlases, const std::vector<std::pair<const sNode*, glm::mat4>>& l_vRest,
                  const glm::mat3& l_mat3Place, const glm::vec4& l_v4T, sDrawList& l_oOut);
    void f_After(size_t l_nJ, sDrawList& l_oOut);
};

}  // namespace toms::anim
