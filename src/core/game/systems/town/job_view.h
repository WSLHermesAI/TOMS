// job_view.h -- a job of the town on the screen (docs/gameplay/50_TOWN_WORK.md §6): its place, the pictures of its play (job_play.h),
// the bars, and an effect for everything that happens. Behind the board and a job's result: that place, soft and dark.
// Nothing else is drawn meanwhile, not the town nor the main screen.
//
// Made once with the game; each frame it is handed the scene and the cues (f_Update) and draws under the UI (f_Draw). All its
// pictures are one page (atlas/work.atlas), so a frame is a few draw calls. f_Ahead reads the files on another thread.
#pragma once

#include "game_fwd.h"
#include "job_play.h"
#include "particle_fx.h"
#include "resource_types.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

namespace toms {

struct sJobViewData {
    cIRenderer*& m_pRen;
    std::unique_ptr<toms::res::cResourceManager>& m_upRes;
    const sGameSettings& m_oSettings;
};

class cJobView : private sJobViewData {
public:
    using sData = sJobViewData;
    explicit cJobView(const sData& l_oD) : sJobViewData(l_oD) {}

    void f_Ahead(const std::vector<std::string>& l_vPlays);        // the main screen shows: the files are read, once
    void f_Update(int l_iDtMs, sJobScene l_oScene, const std::vector<sJobCue>& l_vCues);
    void f_Close();                                                 // its pictures are let go
    void f_Draw();
    glm::vec2 f_ToField(float l_fX, float l_fY) const;             // a point of the canvas on the job's field

private:
    struct sLive { toms::fx::cEffectInstance m_oFx; bool m_bBehind = false; };
    struct sFit { float m_fScale = 1.0f; glm::vec2 m_v2At{0.0f}; };   // the field on the canvas
    sFit f_Fit() const;
    void f_Load();
    void f_Play(const char* l_pszEffect, const sJobCue& l_oC, bool l_bBehind);
    void f_DrawPlace(const sFit& l_oF);
    void f_DrawSprite(const sJobSprite& l_oS, const sFit& l_oF);
    void f_DrawBar(const sJobSprite& l_oS, const sFit& l_oF, const glm::vec4& l_v4Color);
    void f_DrawBars(const sFit& l_oF);
    void f_DrawEffects(const sFit& l_oF, bool l_bBehind);
    void f_Quad(const float l_arrRect[4], const float l_arrUv[4], const glm::vec4& l_v4Color, uint16_t l_u16Tex);

    sJobScene m_oScene;
    std::string m_strPlace;                                         // whose pictures are loaded
    std::shared_ptr<toms::res::cAtlasRes> m_spAtlas;
    std::shared_ptr<toms::res::cParticleRes> m_spFx;
    std::shared_ptr<toms::res::cTextureRes> m_spPlace, m_spSoft;
    std::vector<sLive> m_vLive;
    toms::fx::cEffectInstance m_oAir;
    float m_fClock = 0.0f, m_fShake = 0.0f, m_fPunch = 0.0f;      // seconds; field pixels; how much nearer
    bool m_bAhead = false;
};

}  // namespace toms
