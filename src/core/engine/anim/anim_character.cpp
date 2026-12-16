// anim_character.cpp -- one character's clip fitted to another sprite: its body, and its hand where the new one's is.
#include "anim_clip.h"
#include "sprite_mesh.h"

#include <algorithm>

namespace toms::anim {

const sNode* f_FindNode(const sNode& l_oRoot, const std::string& l_strName) {
    if (l_oRoot.m_strName == l_strName) return &l_oRoot;
    for (const sNode& l_oC : l_oRoot.m_vChildren)
        if (const sNode* l_pF = f_FindNode(l_oC, l_strName)) return l_pF;
    return nullptr;
}

glm::vec2 f_CharacterHandOffset(const glm::vec2& l_v2Hand, const toms::sSpriteBox& l_oFrom, const toms::sSpriteBox& l_oTo) {
    if (l_oFrom.f_Empty() || l_oTo.f_Empty()) return glm::vec2(0.0f);
    // Both bodies pivoted at the bottom centre: body space x from the centre, y up from the feet (negative).
    auto l_fnTop = [](const toms::sSpriteBox& l_oB) { return l_oB.m_fTop - l_oB.m_fOrigH; };
    auto l_fnBottom = [](const toms::sSpriteBox& l_oB) { return l_oB.m_fBottom - l_oB.m_fOrigH; };
    auto l_fnRight = [](const toms::sSpriteBox& l_oB) { return l_oB.m_fRight - l_oB.m_fOrigW * 0.5f; };
    const float l_fShare = (l_v2Hand.y - l_fnTop(l_oFrom)) / (l_fnBottom(l_oFrom) - l_fnTop(l_oFrom));   // 0 = top of the head, 1 = the feet
    const float l_fY = l_fnTop(l_oTo) + l_fShare * (l_fnBottom(l_oTo) - l_fnTop(l_oTo));
    const float l_fX = l_v2Hand.x + (l_fnRight(l_oTo) - l_fnRight(l_oFrom));
    return glm::vec2(l_fX - l_v2Hand.x, l_fY - l_v2Hand.y);
}

namespace {
void f_FitWalk(sNode& l_oN, const std::string& l_strSprite, const glm::vec2& l_v2Offset) {
    if (l_oN.m_strName == "body") {
        l_oN.m_strSprite = l_strSprite;
        for (auto& l_oK : l_oN.m_vSpriteKeys)
            if (!l_oK.m_oV.empty()) l_oK.m_oV = l_strSprite;
    }
    if (l_oN.m_strName == "hand") {
        l_oN.m_v3Pos += glm::vec3(l_v2Offset, 0.0f);
        for (auto& l_oK : l_oN.m_vPosKeys) l_oK.m_oV += glm::vec3(l_v2Offset, 0.0f);
    }
    for (sNode& l_oC : l_oN.m_vChildren) f_FitWalk(l_oC, l_strSprite, l_v2Offset);
}
}  // namespace

sClip f_FitCharacter(const sClip& l_oC, const std::string& l_strSprite,
                  const std::function<bool(const std::string&, toms::sSpriteBox&)>& l_fnBoxOf, const glm::vec2& l_v2Extra) {
    sClip l_oOut = l_oC;
    const sNode* l_pBody = f_FindNode(l_oC.m_oRoot, "body");
    const sNode* l_pHand = f_FindNode(l_oC.m_oRoot, "hand");
    glm::vec2 l_v2Offset = l_v2Extra;
    toms::sSpriteBox l_oFrom, l_oTo;
    if (l_pBody && l_pHand && l_fnBoxOf && l_fnBoxOf(l_pBody->m_strSprite, l_oFrom) && l_fnBoxOf(l_strSprite, l_oTo))
        l_v2Offset += f_CharacterHandOffset(glm::vec2(l_pHand->m_v3Pos), l_oFrom, l_oTo);
    // A bare name keeps the body's atlas: "player_mage" for a body "game:player" is "game:player_mage".
    std::string l_strRef = l_strSprite;
    if (l_pBody && l_strSprite.find(':') == std::string::npos) {
        const sSpriteRef l_oWas = f_ParseSpriteRef(l_pBody->m_strSprite);
        if (!l_oWas.m_strAtlas.empty()) l_strRef = f_SpriteRef(l_oWas.m_strAtlas, l_strSprite);
    }
    f_FitWalk(l_oOut.m_oRoot, l_strRef, l_v2Offset);
    return l_oOut;
}

}  // namespace toms::anim
