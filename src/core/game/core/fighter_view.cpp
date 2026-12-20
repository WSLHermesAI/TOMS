#include "fighter_view.h"
#include <algorithm>
#include "anim_set.h"
#include "resource_types.h"

namespace toms {

cAnimFighterView::cAnimFighterView(std::shared_ptr<res::cAnimRes> l_spCharacter, std::shared_ptr<res::cAnimRes> l_spHeld,
                                 Fit l_fnFit, float l_fUnitsTall, bool l_bBoxSide, std::shared_ptr<res::cAnimRes> l_spHeldFar)
    : m_spCharacter(std::move(l_spCharacter)), m_spHeld(std::move(l_spHeld)), m_spHeldFar(std::move(l_spHeldFar)), m_fnFit(std::move(l_fnFit)),
      m_fUnits(l_fUnitsTall > 0.0f ? l_fUnitsTall : 32.0f), m_bBoxSide(l_bBoxSide) {}

bool cAnimFighterView::f_Has(const std::string& l_strClip) const {
    return (m_spCharacter && m_spCharacter->f_Find(l_strClip)) || (m_spHeld && m_spHeld->f_Find(l_strClip));
}

// A weapon's clip for this state: its own, else (with a character clip to follow) its idle: a weapon file of one picture
// has only that, and the hand moves it (make_hero_set.py; docs/engine/05 "Animation sets").
static const anim::sClip* f_HeldClipFor(const std::shared_ptr<res::cAnimRes>& l_spHeld, const std::string& l_strClip, bool l_bBody) {
    if (!l_spHeld) return nullptr;
    if (const anim::sClip* l_pC = l_spHeld->f_Find(l_strClip)) return l_pC;
    return l_bBody ? l_spHeld->f_Find(anim::g_pszHeldIdleClip) : nullptr;
}

bool cAnimFighterView::f_Play(const std::string& l_strClip, bool l_bRestart) {
    if (!f_Has(l_strClip)) return false;
    if (l_strClip == m_strClip && !l_bRestart) return true;
    const anim::sClip* l_pBody = m_spCharacter ? m_spCharacter->f_Find(l_strClip) : nullptr;
    if (l_pBody) {
        m_oFitted = m_fnFit ? m_fnFit(*l_pBody) : *l_pBody;
        l_pBody = &m_oFitted;
    }
    m_oRig.f_Play(l_pBody, f_HeldClipFor(m_spHeld, l_strClip, l_pBody != nullptr), f_HeldClipFor(m_spHeldFar, l_strClip, l_pBody != nullptr));
    m_strClip = l_strClip;
    return true;
}

void cAnimFighterView::f_Stop() {
    m_oRig.f_Stop();
    m_strClip.clear();
}

void cAnimFighterView::f_Update(int l_iDtMs) {
    m_oRig.f_Update(l_iDtMs);
    m_oRig.f_TakeEvents();   // (release / hit / miss: the battle's own timers place the numbers)
}

void cAnimFighterView::f_Draw(cIRenderer* l_pRen, const glm::vec4& l_v4Box) const {
    static const anim::sAtlasSet l_oNone;
    if (m_strClip.empty()) return;
    const float l_fFill = m_bBoxSide ? std::min(l_v4Box.z, l_v4Box.w) : l_v4Box.w;
    m_oRig.f_Draw(l_pRen, m_spCharacter ? m_spCharacter->f_Atlases() : l_oNone, m_spHeld ? m_spHeld->f_Atlases() : l_oNone,
                anim::f_Placement(l_v4Box.x + l_v4Box.z / 2.0f, l_v4Box.y + l_v4Box.w, l_fFill / m_fUnits),
                m_v4Tint == glm::vec4(1.0f) ? nullptr : &m_v4Tint[0], m_spHeldFar ? &m_spHeldFar->f_Atlases() : nullptr);
}

}  // namespace toms
