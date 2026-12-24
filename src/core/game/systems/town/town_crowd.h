// town_crowd.h -- the rescued people in the 3D town (docs/gameplay/40_TOWN_PEOPLE.md), put together: who they are and who is home
// (town_people.h), where they can walk (town_walk_map.h), what they do (town_folk.h), their pictures, words and names.
// cTownView keeps one, gives it the plan, the hero's place and the frame's view, and is asked nothing back.
#pragma once

#include "game_fwd.h"
#include "town_cast.h"
#include "town_favors.h"
#include "town_folk.h"
#include "town_people.h"
#include "town_walk_map.h"

#include <glm/glm.hpp>

#include <functional>
#include <string>
#include <vector>

namespace toms {

class cTownLabels;
class cTownPlan;

struct sTownCrowdData {
    cIRenderer*& m_pRen;
    toms::cLocale& m_oLocale;
    toms::cGameArt& m_oArt;
    toms::cActorCast& m_oCast;
};

struct sTownLook {                                // the frame's view
    glm::mat4 m_mat4ViewProj{1.0f};
    glm::vec3 m_v3Eye{0.0f};
    std::function<bool(const glm::vec3&, glm::vec2&)> m_fnToScreen;   // a point of the town -> the canvas; false: off it
    const cTownPlan* m_pPlan = nullptr;           // what hides a head
    bool m_bNear = false;                         // behind the hero (names of those near), not the whole town
};

class cTownCrowd : private sTownCrowdData {
public:
    using sData = sTownCrowdData;
    explicit cTownCrowd(const sData& l_oD) : sTownCrowdData(l_oD) {}

    void f_Seed(uint32_t l_uSeed) { m_oFolk.f_Seed(l_uSeed); }
    void f_Load(const nlohmann::json& l_jFile);   // data/town_people.json
    void f_SetRecord(std::function<std::string(const std::string&)> l_fnPlaceFlag, cRescueBook::tFlag l_fnFlag);
    bool f_Read();                                // the record again; true: somebody came home (or a new run)
    int f_Rescued() const { return m_oBook.f_Rescued(); }
    void f_Enter(const cTownPlan& l_oPlan, bool l_bFresh, bool l_bNewMap, const glm::vec2& l_v2Meet);   // newMap: the town changed

    void f_Update(float l_fDt, const glm::vec2& l_v2Hero) { m_oFolk.f_Update(l_fDt, l_v2Hero); }
    int f_Near(const glm::vec2& l_v2Hero) const { return m_oFolk.f_Near(l_v2Hero); }
    int f_Under(const glm::vec2& l_v2Px, const sTownLook& l_oLook) const;   // the person a tap is on, or -1
    bool f_IsOut(int l_iWho) const { return l_iWho >= 0 && l_iWho < (int)m_oFolk.f_Walkers().size() && m_oFolk.f_Walkers()[(size_t)l_iWho].f_Out(); }
    const glm::vec2& f_At(int l_iWho) const { return m_oFolk.f_Walkers()[(size_t)l_iWho].m_v2At; }
    std::string f_Name(int l_iWho) const;
    const sTownPerson& f_Person(int l_iWho) const { return m_oPeople.m_vPeople[(size_t)l_iWho]; }
    void f_Hold(int l_iWho) { m_oFolk.f_Hold(l_iWho); }
    void f_Met(int l_iWho) { m_oFolk.f_Met(l_iWho); }

    void f_FillUi(sUiMain& l_oM, const sTownLook& l_oLook, const glm::vec2& l_v2Hero, cTownLabels& l_oLabels) const;
    void f_AddShadows(std::vector<glm::vec4>& l_vOut) const;
    void f_Draw(const sTownLook& l_oLook, double l_dClockMs);
    const cTownFolk& f_Folk() const { return m_oFolk; }

    // Gifts and requests (town_favors.h): how many of an item the hero has, its name
    void f_SetItems(std::function<int(const std::string&)> l_fnHeld, std::function<std::string(const std::string&)> l_fnName) { m_fnHeld = std::move(l_fnHeld); m_fnItemName = std::move(l_fnName); }
    bool f_Dress(nlohmann::json& l_jTalk, const std::string& l_strWho);   // that person's talk, with what they give or ask before it
    int f_Asking() const { return m_iAsking; }   // who has the request open now, or -1
    int f_On3D() const { return m_iOn3D; }       // how many the last frame drew as 3D figures

private:
    sTownPeople m_oPeople;
    cRescueBook m_oBook;
    cTownWalkMap m_oMap;
    cTownFolk m_oFolk;
    cTownFavors m_oFavors;
    cTownCast m_oFigures;
    const sTownRequest* m_pOpen = nullptr;
    int m_iAsking = -1, m_iOn3D = 0;
    std::function<int(const std::string&)> m_fnHeld;
    std::function<std::string(const std::string&)> m_fnItemName;
    std::function<std::string(const std::string&)> m_fnPlaceFlag;
    cRescueBook::tFlag m_fnFlag;
};

}  // namespace toms
