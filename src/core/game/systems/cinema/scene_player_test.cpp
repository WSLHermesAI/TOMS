// scene_player_test.cpp -- a cinematic without the game (docs/gameplay/48_CINEMATIC_STORY.md): its file read and checked (scene_book.h), its
// steps, waits, answers and skipping (scene_player.h), its camera keeping people in the picture (scene_camera.h), and every
// scene of the game (assets/data/cinematics) free of mistakes. Run in assets/. Exits 0 on success.
#include "scene_book.h"
#include "scene_camera.h"
#include "scene_player.h"

#include <cstdio>
#include <filesystem>
#include <fstream>

using namespace toms;
using nlohmann::json;

namespace {

int g_iFail = 0;
void f_Check(bool l_bOk, const char* l_pszWhat) { if (!l_bOk) { std::printf("FAIL: %s\n", l_pszWhat); g_iFail++; } }

json f_Load(const std::filesystem::path& l_oPath) {
    std::ifstream l_oF(l_oPath, std::ios::binary);
    return l_oF ? json::parse(l_oF, nullptr, false) : json();
}

json f_Small() {   // floor of a scene: two lines, an answer, a play in time, a fight, the end
    return json::parse(R"({"id":"t","title":{"zh_TW":"t","en":"t"},"place":"village",
      "cast":{"a":{"actor":"folk_baker","at":"m"},"h":{"actor":"@hero","at":"n"}},"marks":{"m":[0,0,0],"n":[2,0,0]},
      "steps":[
        {"id":"talk","end":"press","words":[{"at":0,"who":"a","text":{"zh_TW":"ab","en":"abcdefghij"}},{"at":500,"text":{"zh_TW":"c","en":"second"}}],
         "actors":[{"at":900,"who":"a","do":"walk","to":"n"}],"story":[{"at":950,"type":"setFlag"}]},
        {"id":"ask","end":"choice","again":true,"choices":[{"label":{"zh_TW":"1","en":"1"},"next":"fight"},{"label":{"zh_TW":"2","en":"2"},"next":"blow","story":[{"type":"addGold"}]}]},
        {"id":"blow","end":"play","play":{"ms":1000,"from":0.4,"to":0.8},"good":{"next":"fight"},"late":{"next":"ow"}},
        {"id":"ow","end":"time","ms":300,"sounds":[{"at":0,"sound":"sfx.walk"}]},
        {"id":"fight","end":"fight","monsters":[{"enemy":"slime"}]},
        {"id":"last","end":"time","ms":200,"story":[{"at":100,"type":"rescue"}]}]})");
}

struct sSeen { int m_iStory = 0, m_iQuickSounds = 0, m_iFights = 0, m_iEnds = 0; std::vector<std::string> m_vTypes; };

sScenePlayerEvents f_Events(sSeen& l_oS) {
    sScenePlayerEvents l_oE;
    l_oE.m_fnCue = [&l_oS](const sSceneCue& l_oC, bool l_bQuick) {
        if (l_oC.m_eTrack == eSceneTrack::Story) { l_oS.m_iStory++; l_oS.m_vTypes.push_back(l_oC.m_jData.value("type", "")); }
        if (l_oC.m_eTrack == eSceneTrack::Sound && l_bQuick) l_oS.m_iQuickSounds++;
    };
    l_oE.m_fnFight = [&l_oS](const sSceneStep&) { l_oS.m_iFights++; };
    l_oE.m_fnEnd = [&l_oS] { l_oS.m_iEnds++; };
    l_oE.m_fnText = [](const json& l_jT) { return l_jT.value("en", ""); };
    return l_oE;
}

void f_Run(cScenePlayer& l_oP, int l_iMs) { for (int l_iT = 0; l_iT < l_iMs; l_iT += 20) l_oP.f_Update(20); }
std::string f_At(const cScenePlayer& l_oP) { return l_oP.f_Step() ? l_oP.f_Step()->m_strId : ""; }

void f_PlayerTests() {
    const sScene l_oScene = cSceneBook::f_Read(f_Small());
    f_Check(l_oScene.m_vSteps.size() == 6 && l_oScene.f_Again() == 1, "the file's steps, and where the next try starts");
    {   // nobody presses: a line is typed, the next waits until it can be read, the step waits for a key
        sSeen l_oS;
        cScenePlayer l_oP;
        l_oP.f_Start(l_oScene, 0, f_Events(l_oS));
        l_oP.f_Update(20);
        l_oP.f_Update(20);
        f_Check(l_oP.f_Shown().size() < 10 && !l_oP.f_KeyMark(), "a line comes letter by letter");
        f_Run(l_oP, 700);
        f_Check(l_oP.f_Shown() == "abcdefghij", "the first line stays until it can be read");
        f_Run(l_oP, 9000);
        f_Check(f_At(l_oP) == "talk" && l_oP.f_State() == eSceneState::Key && l_oP.f_Shown() == "second" && l_oP.f_KeyMark(), "at its end the step waits for a key");
        f_Check(l_oS.m_iStory == 1, "its story action came once");
        l_oP.f_Press();
        f_Check(f_At(l_oP) == "ask", "the key goes on");
    }
    {   // a player in a hurry: the whole line, the next line, the next step; nothing is lost
        sSeen l_oS;
        cScenePlayer l_oP;
        l_oP.f_Start(l_oScene, 0, f_Events(l_oS));
        l_oP.f_Update(20);
        l_oP.f_Press();
        f_Check(l_oP.f_LineWhole() && f_At(l_oP) == "talk", "the first press: the whole line");
        l_oP.f_Press();
        l_oP.f_Press();
        f_Check(l_oP.f_Shown() == "second", "then the next line");
        l_oP.f_Press();
        f_Check(f_At(l_oP) == "ask" && l_oS.m_iStory == 1, "then on, and what the step gives is given");
        f_Run(l_oP, 100);
        f_Check(l_oP.f_State() == eSceneState::Choice, "it waits for the answer");
        l_oP.f_MoveChoice(-1);
        f_Check(l_oP.f_Choice() == 1, "the mark goes round");
        l_oP.f_Press();
        f_Check(f_At(l_oP) == "blow" && l_oS.m_vTypes.back() == "addGold", "the answer's own way and its story");
        f_Run(l_oP, 40);
        f_Run(l_oP, 600);
        l_oP.f_Press();
        f_Check(f_At(l_oP) == "fight", "pressed in time");
    }
    {   // the play missed; the fight; the end
        sSeen l_oS;
        cScenePlayer l_oP;
        l_oP.f_Start(l_oScene, 2, f_Events(l_oS));
        f_Run(l_oP, 100);
        l_oP.f_Press();
        f_Check(f_At(l_oP) == "ow", "pressed too early: the other way");
        f_Run(l_oP, 400);
        f_Check(l_oP.f_State() == eSceneState::Fight && l_oS.m_iFights == 1, "the fight is asked for once");
        l_oP.f_Press();
        l_oP.f_Skip();
        f_Run(l_oP, 5000);
        f_Check(l_oP.f_State() == eSceneState::Fight && l_oS.m_iFights == 1, "nothing but winning ends it");
        l_oP.f_FightWon();
        f_Run(l_oP, 400);
        f_Check(!l_oP.f_On() && l_oS.m_iEnds == 1 && l_oS.m_vTypes.back() == "rescue", "the rest after it, and one end");
    }
    {   // skipping stops where the player has something to say, and still gives everything
        sSeen l_oS;
        cScenePlayer l_oP;
        l_oP.f_Start(l_oScene, 0, f_Events(l_oS));
        l_oP.f_Skip();
        f_Check(f_At(l_oP) == "ask" && l_oP.f_State() == eSceneState::Choice && l_oS.m_iStory == 1, "skipping stops at an answer");
        l_oP.f_Choose(1);
        l_oP.f_Skip();
        f_Check(l_oP.f_State() == eSceneState::Fight, "...and at the fight, the play in time taken as done");
        l_oP.f_FightWon();
        l_oP.f_Skip();
        f_Check(l_oS.m_iEnds == 1 && l_oS.m_vTypes.back() == "rescue", "skipped to the end, the rescue is not lost");
    }
}

void f_BookTests() {
    json l_jS = f_Small();
    l_jS["uses"] = cSceneBook::f_Uses(l_jS);
    f_Check(l_jS["uses"]["actors"] == json::array({"folk_baker"}) && l_jS["uses"]["monsters"] == json::array({"slime"}) && l_jS["uses"]["sounds"] == json::array({"sfx.walk"}),
            "the list of what it uses, without the hero");
    f_Check(cSceneBook::f_Problems(l_jS, {}).empty(), "a good scene has no problems");
    json l_jBad = l_jS;
    l_jBad["steps"][1]["choices"][0]["next"] = "nowhere";
    l_jBad["steps"][0]["actors"][0]["who"] = "ghost";
    l_jBad["steps"][0]["words"][0]["text"].erase("en");
    l_jBad["steps"][3]["sounds"][0]["sound"] = "sfx.other";
    f_Check(cSceneBook::f_Problems(l_jBad, {}).size() == 4, "each mistake is told: a missing step, nobody of that name, a missing text, an old list");
    sSceneCatalog l_oCat;
    l_oCat.m_setSounds = {"sfx.nothing"};
    f_Check(cSceneBook::f_Problems(l_jS, l_oCat).size() == 1, "a sound the game does not have");
    f_Check(cSceneBook::f_Read(json(3)).m_vSteps.empty() && !cSceneBook::f_Problems(json(3), {}).empty(), "no scene at all");
}

// Steps and answers with a condition: only those that hold now are played (docs/gameplay/48 §9)
void f_ForNowTests() {
    json l_jS = f_Small();
    const size_t l_nAll = l_jS["steps"].size();
    l_jS["steps"][0]["requires"] = {{"flag", "never"}};
    l_jS["steps"][1]["choices"][1]["requires"] = {{"flag", "never"}};
    l_jS["steps"][2]["requires"] = {{"flag", "now"}};
    const json l_jNow = cSceneBook::f_ForNow(l_jS, [](const json& l_jC) { return l_jC.value("flag", "") == "now"; });
    f_Check(l_jNow["steps"].size() == l_nAll - 1 && l_jNow["steps"][0]["id"] == "ask", "a step whose condition fails is left out, one whose holds stays");
    f_Check(l_jNow["steps"][0]["choices"].size() == 1, "...and so is an answer");
    f_Check(cSceneBook::f_ForNow(json(), [](const json&) { return true; }).is_null(), "no scene stays no scene");
}

void f_CameraTests() {
    const sSceneBody l_oA{glm::vec3(-1.0f, 0.0f, -2.0f), 0.4f, 1.4f}, l_oB{glm::vec3(1.6f, 0.0f, -1.0f), -0.8f, 1.8f};
    for (float l_fWide : {16.0f, 4.0f, 9.0f}) {
        const float l_fHigh = l_fWide == 9.0f ? 16.0f : l_fWide == 4.0f ? 3.0f : 9.0f;
        for (const char* l_pszShot : {"wide", "two", "low", "orbit", "follow", "close"}) {
            cSceneCamera l_oC;
            l_oC.f_Connect([&](const std::string& l_strWho, sSceneBody& l_oOut) { l_oOut = l_strWho == "a" ? l_oA : l_oB; return true; }, [] { return std::vector<std::string>{"a", "b"}; });
            l_oC.f_SetPicture(l_fWide, l_fHigh);
            const bool l_bClose = std::string(l_pszShot) == "close";
            l_oC.f_Cue({{"shot", l_pszShot}, {"of", l_bClose ? json::array({"a"}) : json::array({"a", "b"})}, {"cut", true}}, true);
            for (int l_iT = 0; l_iT < 40; l_iT++) l_oC.f_Update(33.0f);
            const sSceneView& l_oV = l_oC.f_View();
            const glm::vec3 l_v3Ahead = glm::normalize(l_oV.m_v3Look - l_oV.m_v3Eye), l_v3Right = glm::normalize(glm::cross(l_v3Ahead, glm::vec3(0, 1, 0))), l_v3Up = glm::cross(l_v3Right, l_v3Ahead);
            const float l_fTan = std::tan(glm::radians(l_oV.m_fFovY) * 0.5f);
            bool l_bIn = true;
            for (const sSceneBody* l_pB : {&l_oA, &l_oB}) {
                if (l_bClose && l_pB == &l_oB) continue;
                const glm::vec3 l_v3D = l_pB->m_v3Feet + glm::vec3(0.0f, l_pB->m_fHeight, 0.0f) - l_oV.m_v3Eye;   // the top of the head
                const float l_fDeep = glm::dot(l_v3D, l_v3Ahead);
                l_bIn = l_bIn && l_fDeep > 0.2f && std::fabs(glm::dot(l_v3D, l_v3Right)) < l_fDeep * l_fTan * l_fWide / l_fHigh && std::fabs(glm::dot(l_v3D, l_v3Up)) < l_fDeep * l_fTan;
            }
            f_Check(l_bIn, (std::string("everybody's head is in the picture: ") + l_pszShot + " " + std::to_string((int)l_fWide) + ":" + std::to_string((int)l_fHigh)).c_str());
        }
    }
}

void f_ShippedScenes() {
    sSceneCatalog l_oCat;
    const json l_jActors = f_Load("data/actors3d.json"), l_jRes = f_Load("media/resources.json"), l_jFoes = f_Load("data/enemies.json"), l_jFx = f_Load("media/fx/battle.particle");
    auto l_fnNames = [](const json& l_jIn, std::set<std::string>& l_setTo) { for (auto l_oIt = l_jIn.begin(); l_oIt != l_jIn.end(); ++l_oIt) l_setTo.insert(l_oIt.key()); };
    l_fnNames(l_jActors.value("actors", json::object()), l_oCat.m_setActors);
    l_fnNames(l_jRes.value("resources", json::object()), l_oCat.m_setSounds);
    l_fnNames(l_jFoes, l_oCat.m_setMonsters);
    for (const auto& l_jE : l_jFx.value("effects", json::array())) l_oCat.m_setEffects.insert(l_jE.value("name", ""));
    f_Check(!l_oCat.m_setActors.empty() && !l_oCat.m_setSounds.empty() && !l_oCat.m_setMonsters.empty() && !l_oCat.m_setEffects.empty(), "the game's lists are read (run in assets/)");
    int l_iScenes = 0;
    for (const auto& l_oE : std::filesystem::recursive_directory_iterator("data/cinematics")) {
        if (l_oE.path().extension() != ".json") continue;
        l_iScenes++;
        const json l_jScene = f_Load(l_oE.path());
        for (const std::string& l_strP : cSceneBook::f_Problems(l_jScene, l_oCat)) { std::printf("FAIL: %s: %s\n", l_oE.path().generic_string().c_str(), l_strP.c_str()); g_iFail++; }
        f_Check(l_jScene.is_object() && l_jScene.value("id", "") == l_oE.path().stem().string(), "a scene's id is its file's name");
    }
    f_Check(l_iScenes >= 1, "there are scenes");
    for (const auto& l_jE : f_Load("data/story/endings.json").value("endings", json::array())) {   // the endings of the two stories have one each
        const std::string l_strS = l_jE.value("scene", ""), l_strId = l_jE.value("id", "");
        f_Check(l_strS.empty() == (l_strId.size() == 4) && (l_strS.empty() || std::filesystem::exists("data/cinematics/" + l_strS + ".json")), ("the ending's scene is there: " + l_strId).c_str());
    }
    for (const auto& l_oE : std::filesystem::directory_iterator("data/npcs"))
        for (const auto& l_jL : f_Load(l_oE.path()).value("chat", json::object()).value("lines", json::array()))
            if (l_jL.is_object() && l_jL.contains("scene"))
                f_Check(std::filesystem::exists("data/cinematics/" + l_jL["scene"].get<std::string>() + ".json") && !l_jL.value("dialogue", "").empty(), "a talk's scene is there, and its words for where it cannot be shown");
}

}  // namespace

int main() {
    f_BookTests();
    f_ForNowTests();
    f_PlayerTests();
    f_CameraTests();
    f_ShippedScenes();
    std::printf(g_iFail ? "scene_player_test: %d failed\n" : "scene_player_test: all passed\n", g_iFail);
    return g_iFail ? 1 : 0;
}
