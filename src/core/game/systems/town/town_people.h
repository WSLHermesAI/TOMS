// town_people.h -- who can live in the town (assets/data/town_people.json; docs/gameplay/40_TOWN_PEOPLE.md): each person's own data
// (home, the areas they like, their work, pace, lines), and the rescue book: who has been rescued, who is new.
// The record itself is the run's flags, saved with the run: "home.baker" set by the rescue (hub.json names each place's
// flag), "town.met.baker" once the hero talked to them in the town. Rules only (unit.town_folk_test).
#pragma once

#include <glm/glm.hpp>
#include <json.hpp>   // lines are kept as written: a text a language

#include <functional>
#include <string>
#include <vector>

namespace toms {

struct sTownLine {
    nlohmann::json m_jText;                       // {language: text}
    std::string m_strFlag, m_strUntil;            // said only once / only until this flag is set ("": always)
};

struct sTownWork {                                // something to do at an area
    std::string m_strArea, m_strMotion;           // motion: how the picture moves (toms::town_motion)
    glm::vec2 m_v2Seconds{5.0f, 12.0f};
    std::vector<sTownLine> m_vLines;
};

struct sTownPerson {
    std::string m_strId, m_strPlace;              // place: the village place (hub.json) whose flag brings them home and whose talk they give
    std::string m_strName, m_strSprite;            // name: a line of text's key
    std::string m_strActor;                       // their 3D figure (actors3d.json); "" or 3D off: the sprite
    std::vector<std::string> m_vHomes;           // plots' ids in town.json: the first that stands (they move when it is built)
    std::vector<std::string> m_vAreas;            // where they stroll
    std::vector<sTownWork> m_vWork;
    std::vector<sTownLine> m_vLines, m_vGreet;    // to themselves; to the hero coming near
    std::string m_strAloneUntil;                  // nobody chats with them before this flag ("": they do)
    float m_fSpeed = 1.1f, m_fHeight = 1.5f;      // metres a second, metres
    float m_fPause = 0.4f;                        // how likely a walk is broken by a stop on the way
    glm::vec2 m_v2Inside{12.0f, 40.0f};           // seconds at home between two outings
    glm::vec2 m_v2Trips{2.0f, 5.0f};              // places visited in one outing
};

struct sTownChat { std::string m_strA, m_strB; std::vector<sTownLine> m_vLines; };   // two who meet: A, B, A, ... ("": anyone)

struct sTownPeople {
    int m_iMostOut = 10;                          // at most this many in the streets
    std::vector<sTownPerson> m_vPeople;
    std::vector<sTownChat> m_vChats;
    bool f_Load(const nlohmann::json& l_jFile);
};

struct sRescued { bool m_bHome = false, m_bMet = false, m_bRescued = false; };   // here; talked to; freed from the tower (not one who always lived here)

class cRescueBook {
public:
    using tFlag = std::function<bool(const std::string&)>;
    // placeFlag: a village place -> the flag that opens it
    void f_Read(const sTownPeople& l_oPeople, const std::function<std::string(const std::string&)>& l_fnPlaceFlag, const tFlag& l_fnFlag);
    const std::vector<sRescued>& f_Rows() const { return m_vRows; }   // in sTownPeople's order
    int f_Rescued() const { return m_iRescued; }                      // how many were freed: the town's size follows it
    static std::string f_MetFlag(const std::string& l_strId);

private:
    std::vector<sRescued> m_vRows;
    int m_iRescued = 0;
};

}  // namespace toms
