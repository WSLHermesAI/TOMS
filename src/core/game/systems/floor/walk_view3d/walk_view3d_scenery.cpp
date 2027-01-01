// walk_view3d_scenery.cpp -- the floor's scenery (docs/gameplay/44_FLOOR_SCENERY.md), part of cWalkView3D (walk_view3d.h): the floor
// handed to its layout (floor_scenery.h), the item boxes and the figures in the nooks drawn (floor_props.h), a nook bumped.
#include "walk_view3d.h"

#include "Audio.h"
#include "field_keys.h"
#include "floor_props.h"
#include "floor_rules.h"
#include "floor_air.h"
#include "floor_scenery.h"
#include "game_content.h"
#include "game_names.h"
#include "map_objects.h"
#include "player.h"
#include "render_iface.h"
#include "stage.h"
#include "stage_node.h"
#include "walk_camera.h"
#include "walk_state.h"

#include <json.hpp>
#include <glm/glm.hpp>

#include <cstdio>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

toms::cWalkView3D::cWalkView3D(const sData& l_oD) : sWalkView3DData(l_oD), m_upCamera(std::make_unique<cWalkCamera>()), m_upScenery(std::make_unique<cFloorScenery>()), m_upProps(std::make_unique<cFloorProps>()), m_upAir(std::make_unique<cFloorAir>()) {}
toms::cWalkView3D::~cWalkView3D() = default;

void toms::cWalkView3D::f_SetModelFiles(std::function<std::string(const std::string&)> l_fnResolve) { m_upProps->f_SetFiles(std::move(l_fnResolve)); }
void toms::cWalkView3D::f_DrawAir() {
    if (m_upAir->f_Empty() || !m_fnAirFx) return;
    const std::shared_ptr<toms::res::cParticleRes> l_spFx = m_fnAirFx();
    if (!l_spFx) return;
    m_upAir->f_Draw(m_pRen, l_spFx->f_Atlases(), [this](const glm::vec3& l_v3At) { return f_Walk3DSpriteMatrix(glm::vec2(0.0f), l_v3At, 0.01f); },
                    [this](float l_fX, float l_fZ) { return f_FogSight(l_fX, l_fZ); });
}

void toms::cWalkView3D::f_SetWaitForModels(bool l_bWait) { m_upProps->f_SetWait(l_bWait); }

// The floor as its scenery needs it: what must stay level (doors, gates, cages, a boss of four tiles), what is standing somewhere
// (used up or not: the floor looks the same after a box is opened).
void toms::cWalkView3D::f_BuildScenery(const std::vector<std::string>& l_vRows, const std::string& l_strLook) const {
    toms::sSceneryFloor l_oF;
    l_oF.m_strId = m_oSt.m_strId;
    l_oF.m_strLook = l_strLook;
    l_oF.m_vRows = l_vRows;
    l_oF.m_fWallHeight = f_Walk3DWallHeight();
    l_oF.m_bSmooth = m_oSt.m_bSmoothWalls;
    for (int l_iY = 0; l_iY < m_oSt.m_iHeight; l_iY++)
        for (int l_iX = 0; l_iX < m_oSt.m_iWidth; l_iX++) if (cFloorRules::f_IsDoorCell(m_oSt.f_At(l_iX, l_iY))) l_oF.m_vFlat.push_back({l_iX, l_iY});
    for (const sEntity& l_oE : m_oSt.m_vEntities) {
        const std::string l_strK = l_oE.m_strKind.substr(0, l_oE.m_strKind.find(':') + 1);
        const bool l_bFlat = l_strK == toms::key_prefix::g_pszDoor || l_strK == toms::key_prefix::g_pszGate || l_strK == toms::key_prefix::g_pszCage || l_oE.m_oFp.m_iW > 1 || l_oE.m_oFp.m_iH > 1;
        if (!l_bFlat && l_strK == toms::key_prefix::g_pszMonster) continue;   // (it may stand in the water)
        for (int l_iY = 0; l_iY < l_oE.m_oFp.m_iH; l_iY++)
            for (int l_iX = 0; l_iX < l_oE.m_oFp.m_iW; l_iX++) (l_bFlat ? l_oF.m_vFlat : l_oF.m_vTaken).push_back({l_oE.m_iX + l_iX, l_oE.m_iY + l_iY});
    }
    m_upScenery->f_Build(l_oF);
    m_upProps->f_ForgetNooks();
    for (const toms::sNook& l_oN : m_upScenery->f_Nooks())
        std::fprintf(stderr, "[scenery] %s: %s at (%d, %d), met from (%d, %d)\n", l_oF.m_strId.c_str(), l_oN.m_strPiece.c_str(), l_oN.m_v2Cell.x, l_oN.m_v2Cell.y, l_oN.m_v2Front.x, l_oN.m_v2Front.y);
}

float toms::cWalkView3D::f_GroundY(float l_fX, float l_fZ) const { return m_upScenery->f_GroundAt(l_fX, l_fZ); }
float toms::cWalkView3D::f_SurfaceY(float l_fX, float l_fZ) const { return m_upScenery->f_SurfaceAt(l_fX, l_fZ); }
bool toms::cWalkView3D::f_MoodsOn() const { return m_upScenery->f_MoodsOn(); }
bool toms::cWalkView3D::f_BoxesOn() const { return m_upScenery->f_BoxesOn() && m_upProps->f_Ready(); }
int toms::cWalkView3D::f_BoxOpenMs() const { return m_upScenery->f_BoxOpenMs(); }
bool toms::cWalkView3D::f_BoxPeek() const { return m_upScenery->f_BoxPeek(); }
glm::vec3 toms::cWalkView3D::f_BoxColor(const std::string& l_strItem) const { return m_upScenery->f_BoxColor(l_strItem); }

float toms::cWalkView3D::f_HeroNear(int l_iX, int l_iY) const {   // 1 beside it, 0 from two tiles on
    const float l_fFar = glm::length(glm::vec2((float)(m_oPl.m_iX - l_iX), (float)(m_oPl.m_iY - l_iY)));
    return std::clamp(2.0f - l_fFar, 0.0f, 1.0f);
}

// Before the map's sprites: every nook's figure, every box (the objects say which they are: cMapObject::f_BoxLook).
void toms::cWalkView3D::f_DrawScenery() {
    const glm::ivec2 l_v2Hero(m_oPl.m_iX, m_oPl.m_iY);
    if (l_v2Hero != m_v2HeroWas) {   // his last step: the box he steps onto is pushed that way
        const glm::ivec2 l_v2Went = l_v2Hero - m_v2HeroWas;
        m_v2LastStep = std::abs(l_v2Went.x) + std::abs(l_v2Went.y) <= 2 ? l_v2Went : glm::ivec2(0, -1);
        m_v2HeroWas = l_v2Hero;
    }
    if (!m_pRen || !m_pRen->f_SupportsWorld() || !m_upScenery->f_On() || !m_upProps->f_Begin(m_oWalk.m_strThingsKit.empty() ? m_upScenery->f_Model() : m_oWalk.m_strThingsKit, m_oWalk.m_dIdleClockMs)) return;
    const float l_fH = f_Walk3DWallHeight();
    for (const toms::sNook& l_oN : m_upScenery->f_Nooks()) {
        const toms::sNookKind* l_pK = m_upScenery->f_NookKind(l_oN.m_strPiece);
        const glm::vec3 l_v3At((float)l_oN.m_v2Cell.x, 0.0f, (float)l_oN.m_v2Cell.y);
        if (!l_pK || !f_Walk3DWorthDrawing(l_v3At, l_v3At + glm::vec3(1.0f, l_fH + 0.5f, 1.0f), false)) continue;
        m_upProps->f_DrawNook(m_pRen, l_oN, *l_pK, f_GroundY(l_v3At.x + 0.5f, l_v3At.z + 0.5f), glm::vec2(l_v2Hero) + 0.5f);
    }
    if (!f_BoxesOn()) return;
    for (const auto& l_spO : m_oFloor.f_Objects()) {
        toms::sBoxLook l_oB;
        const sEntity* l_pE = l_spO->f_Entity();
        if (!l_pE || !l_spO->f_BoxLook(l_oB)) continue;
        const float l_fX = (float)l_pE->m_iX + 0.5f, l_fZ = (float)l_pE->m_iY + 0.5f;
        if (!f_Walk3DWorthDrawing(glm::vec3(l_fX - 0.7f, -0.2f, l_fZ - 0.7f), glm::vec3(l_fX + 0.7f, 1.2f, l_fZ + 0.7f), true)) continue;
        toms::sBoxPlace l_oP;
        l_oP.m_v3At = glm::vec3(l_fX, f_GroundY(l_fX, l_fZ), l_fZ);
        l_oP.m_fYaw = (toms::f_TileRandom(7u, l_pE->m_iX, l_pE->m_iY, 1u) - 0.5f) * 0.7f;
        l_oP.m_fNear = f_HeroNear(l_pE->m_iX, l_pE->m_iY);
        if (l_oB.m_fOpenMs >= 0.0f && l_v2Hero == glm::ivec2(l_pE->m_iX, l_pE->m_iY)) {   // under his feet: pushed ahead (less with a wall there)
            const bool l_bWall = m_oSt.f_At(l_pE->m_iX + m_v2LastStep.x, l_pE->m_iY + m_v2LastStep.y) == '#';
            const float l_fPush = (l_bWall ? 0.26f : 0.5f) * std::min(1.0f, l_oB.m_fOpenMs / 160.0f);
            l_oP.m_v3At += glm::vec3((float)m_v2LastStep.x, 0.0f, (float)m_v2LastStep.y) * l_fPush;
        }
        m_upProps->f_DrawBox(m_pRen, l_oB, l_oP, f_BoxOpenMs());
    }
}

// He walked into a wall: a nook answers with its sound, its move, and a line (its text's key; "": nothing to say).
std::string toms::cWalkView3D::f_BumpNook(int l_iX, int l_iY) {
    const toms::sNook* l_pN = m_upScenery->f_NookAt(l_iX, l_iY);
    const toms::sNookKind* l_pK = l_pN && l_pN->m_v2Front == glm::ivec2(m_oPl.m_iX, m_oPl.m_iY) ? m_upScenery->f_NookKind(l_pN->m_strPiece) : nullptr;
    int l_iTimes = 0;
    if (!l_pK || !m_upProps->f_Bump(*l_pN, l_iTimes)) return std::string();
    if (!l_pK->m_strSound.empty()) m_oAudio.f_Play(l_pK->m_strSound);
    return l_pK->m_vLines.empty() ? std::string() : l_pK->m_vLines[(size_t)(l_iTimes - 1) % l_pK->m_vLines.size()];
}

bool toms::cWalkView3D::f_NookFront(int l_iX, int l_iY, int& l_iFx, int& l_iFy) const {
    const toms::sNook* l_pN = m_upScenery->f_NookAt(l_iX, l_iY);
    if (!l_pN) return false;
    l_iFx = l_pN->m_v2Front.x;
    l_iFy = l_pN->m_v2Front.y;
    return true;
}
