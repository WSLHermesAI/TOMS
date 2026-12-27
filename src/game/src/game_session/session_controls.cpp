// session_controls.cpp -- see game_session.h: which key or gamepad button does what (toms::cControls, docs/gameplay/46), read
// from the real keys each frame; Settings > Controls' own keys; the pointer a gamepad's right stick moves.
#include "game_session.h"

#include "controls.h"
#include "controls_screen.h"
#include "game.h"
#include "imgui_bgfx.h"
#include "key_finger.h"
#include "ui_names.h"

#include <glm/glm.hpp>
#include <imgui.h>

#include <algorithm>
#include <cstdio>

namespace toms::next {

namespace {
constexpr int g_iPadPointerMs = 5000;        // the gamepad's pointer goes away when not used this long
constexpr float g_fStickDead = 0.2f;
}  // namespace

// Each action's real keys, read again whenever a key was changed. A name the window does not know is said once.
void cGameSession::f_RefreshActionKeys() {
    const toms::cControls& l_oC = m_upGame->f_Controls();
    if (l_oC.f_Revision() == m_iControlsRevision) return;
    m_iControlsRevision = l_oC.f_Revision();
    m_vActionKeys.assign(l_oC.f_Actions().size(), {});
    for (size_t l_nA = 0; l_nA < l_oC.f_Actions().size(); l_nA++)
        for (const std::string& l_strName : l_oC.f_Actions()[l_nA].m_vKeys) {
            eKey l_eK = eKey::Count;
            if (f_KeyFromName(l_strName, l_eK)) m_vActionKeys[l_nA].push_back(l_eK);
            else std::fprintf(stderr, "[keymap] %s: no key named \"%s\" (data/keymap.json)\n", l_oC.f_Actions()[l_nA].m_strId.c_str(), l_strName.c_str());
        }
}

bool cGameSession::f_ActionHeld(const sInputState& l_oRaw, const char* l_pszAction) const {
    const int l_iA = m_upGame->f_Controls().f_Index(l_pszAction);
    if (l_iA < 0 || l_iA >= (int)m_vActionKeys.size()) return false;
    for (eKey l_eK : m_vActionKeys[(size_t)l_iA]) if (l_oRaw.f_IsDown(l_eK)) return true;
    return false;
}

bool cGameSession::f_ActionPressed(const sInputState& l_oRaw, const char* l_pszAction) const {
    const int l_iA = m_upGame->f_Controls().f_Index(l_pszAction);
    if (l_iA < 0 || l_iA >= (int)m_vActionKeys.size()) return false;
    for (eKey l_eK : m_vActionKeys[(size_t)l_iA]) if (l_oRaw.f_IsDown(l_eK) && !m_arrRawWas[(size_t)l_eK]) return true;
    return false;
}

// The screens below read plain keys (the arrows, Enter, Esc, F, ...): here each is held when its action's keys are, whatever
// those are now. The debug keys and the digits stay themselves (a digit given to an action is that action's only).
sInputState cGameSession::f_MapKeys(const sInputState& l_oRaw) const {
    sInputState l_oOut = l_oRaw;
    for (eKey l_eK : {eKey::W, eKey::A, eKey::S, eKey::D, eKey::Space}) l_oOut.m_arrDown[(size_t)l_eK] = false;
    static const struct { eKey m_eKey; const char* m_pszAction; } l_arrMap[] = {
        {eKey::Up, toms::walk_action::g_pszForward},   {eKey::Down, toms::walk_action::g_pszBack},     {eKey::Left, toms::walk_action::g_pszLeft},
        {eKey::Right, toms::walk_action::g_pszRight},  {eKey::Enter, toms::control::g_pszConfirm},     {eKey::Escape, toms::control::g_pszCancel},
        {eKey::Tab, toms::control::g_pszStages},       {eKey::F, toms::control::g_pszGuard},           {eKey::G, toms::control::g_pszUltimate},
        {eKey::H, toms::control::g_pszAbility},        {eKey::C, toms::control::g_pszStatus},          {eKey::I, toms::control::g_pszBag},
        {eKey::B, toms::control::g_pszStore},          {eKey::Q, toms::control::g_pszTabPrev},         {eKey::E, toms::control::g_pszTabNext},
        {eKey::X, toms::control::g_pszInfo}};
    for (const auto& l_oM : l_arrMap) l_oOut.m_arrDown[(size_t)l_oM.m_eKey] = f_ActionHeld(l_oRaw, l_oM.m_pszAction);
    for (const std::vector<eKey>& l_vKeys : m_vActionKeys)
        for (eKey l_eK : l_vKeys) if (l_eK >= eKey::Num1 && l_eK <= eKey::Num9) l_oOut.m_arrDown[(size_t)l_eK] = false;
    return l_oOut;
}

// Settings > Controls: while it waits, the next key pressed is the new one; else the directions, confirm and back
void cGameSession::f_KeysControls(const sInputState& l_oRaw) {
    toms::cControlsScreen& l_oS = m_upGame->f_ControlsScreen();
    if (l_oS.f_Capturing()) {
        for (const std::string& l_strName : toms::cControls::f_Names()) {
            eKey l_eK = eKey::Count;
            if (!f_KeyFromName(l_strName, l_eK) || !l_oRaw.f_IsDown(l_eK) || m_arrRawWas[(size_t)l_eK]) continue;
            l_oS.f_Key(l_strName);
            return;
        }
        return;
    }
    if (f_ActionPressed(l_oRaw, toms::walk_action::g_pszForward)) l_oS.f_Move(0, -1);
    else if (f_ActionPressed(l_oRaw, toms::walk_action::g_pszBack)) l_oS.f_Move(0, 1);
    else if (f_ActionPressed(l_oRaw, toms::walk_action::g_pszLeft)) l_oS.f_Move(-1, 0);
    else if (f_ActionPressed(l_oRaw, toms::walk_action::g_pszRight)) l_oS.f_Move(1, 0);
    else if (f_ActionPressed(l_oRaw, toms::control::g_pszConfirm)) l_oS.f_Confirm();
    else if (f_ActionPressed(l_oRaw, toms::control::g_pszCancel)) l_oS.f_Back();
}

// The fight's plays by keys or a gamepad (key_finger.h). True: the directions and confirm are taken.
bool cGameSession::f_KeysPlay(const sInputState& l_oRaw, int l_iDtMs) {
    if (!m_upGame->f_CombatActive() || m_upGame->f_AutoDriving()) return false;
    toms::sKeyFingerFrame l_oF;
    auto l_fnHeld = [&](const char* l_pszA) { return f_ActionHeld(l_oRaw, l_pszA) ? 1 : 0; };
    l_oF.m_v2Dir = {l_fnHeld(toms::walk_action::g_pszRight) - l_fnHeld(toms::walk_action::g_pszLeft), l_fnHeld(toms::walk_action::g_pszBack) - l_fnHeld(toms::walk_action::g_pszForward)};
    l_oF.m_v2Stick = {l_oRaw.m_fStickLX, l_oRaw.m_fStickLY};
    l_oF.m_bConfirm = l_fnHeld(toms::control::g_pszConfirm) != 0;
    l_oF.m_iDtMs = l_iDtMs;
    l_oF.m_bShowRing = m_bKeysLast;
    return m_upGame->f_BattleFinger(l_oF);
}

// The gamepad's pointer, for what only a pointer reaches (cards, a list's buttons): the right stick moves it where nobody
// walks, A clicks. The mouse, a direction, or a few seconds unused put it away. It changes the frame's input.
void cGameSession::f_PadPointer(sInputState& l_oIn, int l_iDtMs, uint32_t l_uDeviceW, uint32_t l_uDeviceH) {
    cGame& l_oG = *m_upGame;
    const bool l_bWalks = !l_oG.f_TitleOpen() && !l_oG.f_CombatActive() && (!l_oG.f_ModalActive() || l_oG.f_TownPlays());
    const glm::vec2 l_v2Stick(l_oIn.m_fStickRX, l_oIn.m_fStickRY);
    const bool l_bMoves = glm::length(l_v2Stick) > g_fStickDead, l_bA = l_oIn.f_IsDown(eKey::PadA);
    const glm::vec2 l_v2Mouse(l_oIn.m_fMouseX, l_oIn.m_fMouseY);
    const bool l_bMouse = glm::length(l_v2Mouse - m_v2RealMouse) > 2.0f || l_oIn.m_bMouseLeft;
    m_v2RealMouse = l_v2Mouse;
    bool l_bPad = l_bMoves, l_bKeys = false;
    for (size_t l_nK = 0; l_nK < (size_t)eKey::Count; l_nK++) if (l_oIn.m_arrDown[l_nK] && !m_arrRawWas[l_nK]) l_bKeys = true;
    if (l_bMouse) m_bKeysLast = false;
    else if (l_bPad || l_bKeys) m_bKeysLast = true;
    const bool l_bAway = l_oIn.f_IsDown(eKey::PadUp) || l_oIn.f_IsDown(eKey::PadDown) || l_oIn.f_IsDown(eKey::PadLeft) || l_oIn.f_IsDown(eKey::PadRight);
    if (l_bWalks || l_oG.f_ControlsScreen().f_Capturing() || (m_iPadPointerMs > 0 && !m_bPadPointerDown && (l_bMouse || l_bAway))) m_iPadPointerMs = 0;
    else if (l_bMoves) {
        if (m_iPadPointerMs <= 0) m_v2PadPointer = {(float)l_uDeviceW * 0.5f, (float)l_uDeviceH * 0.5f};
        m_iPadPointerMs = g_iPadPointerMs;
        const float l_fSpeed = (float)std::min(l_uDeviceW, l_uDeviceH) * 0.0011f * glm::length(l_v2Stick);   // px per ms: slow near the middle
        m_v2PadPointer = glm::clamp(m_v2PadPointer + l_v2Stick * l_fSpeed * (float)l_iDtMs, glm::vec2(0.0f), glm::vec2((float)l_uDeviceW, (float)l_uDeviceH) - 1.0f);
    } else if (m_iPadPointerMs > 0) m_iPadPointerMs = l_bA ? g_iPadPointerMs : m_iPadPointerMs - l_iDtMs;
    m_bPadPointerDown = m_iPadPointerMs > 0 && l_bA;
    if (m_iPadPointerMs <= 0) return;
    l_oIn.m_fMouseX = m_v2PadPointer.x;
    l_oIn.m_fMouseY = m_v2PadPointer.y;
    l_oIn.m_bHasMouse = true;
    l_oIn.m_bMouseLeft = l_bA;
    l_oIn.m_arrDown[(size_t)eKey::PadA] = false;   // (its click, not confirm as well)
}

void cGameSession::f_DrawPadPointer() const {
    if (m_iPadPointerMs <= 0) return;
    ImDrawList* l_pDraw = ImGui::GetForegroundDrawList();
    const ImVec2 l_oAt(m_v2PadPointer.x, m_v2PadPointer.y);
    const float l_fR = m_bPadPointerDown ? 9.0f : 12.0f;
    l_pDraw->AddCircleFilled(l_oAt, l_fR, IM_COL32(255, 213, 74, 90));
    l_pDraw->AddCircle(l_oAt, l_fR, IM_COL32(20, 22, 34, 230), 0, 5.0f);
    l_pDraw->AddCircle(l_oAt, l_fR, IM_COL32(255, 237, 123, 255), 0, 2.5f);
}

}  // namespace toms::next
