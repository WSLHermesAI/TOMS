// screen_size.h -- the size of the screen the game draws on now, in design pixels (canvas.h). It changes as the window does:
// ask each time, never write the numbers (docs/gameplay/12_UI_LAYOUT.md §2.1).
#pragma once
#include "canvas.h"
#include "render_iface.h"

#include <glm/glm.hpp>

namespace toms {

inline constexpr float g_fDefaultW = (float)sCanvas{}.m_uW, g_fDefaultH = (float)sCanvas{}.m_uH;

// No renderer (a unit test, before the start): the default canvas
inline glm::vec2 f_ScreenSize(const cIRenderer* l_pRen) {
    return l_pRen ? glm::vec2((float)l_pRen->f_Width(), (float)l_pRen->f_Height()) : glm::vec2(g_fDefaultW, g_fDefaultH);
}

}  // namespace toms
