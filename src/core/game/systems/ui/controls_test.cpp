// controls_test.cpp -- controls.h: the defaults, a new key, two actions changing places, the fixed keys, what is saved. Plain
// data, no game. Exits 0 on success.
#include "controls.h"

#include <json.hpp>

#include <cstdio>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

using namespace toms;
using tKeys = std::vector<std::string>;

int main() {
    const nlohmann::json l_jMap = nlohmann::json::parse(R"({"fixed": ["up", "enter", "esc", "padUp", "padStart"],
        "walk": {"forward": ["up", "w", "kp8", "padUp"], "camera": ["g", "padY"], "map": ["m", "padX"]},
        "battle": {"guard": ["f", "padX"], "ultimate": ["g", "padY"]},
        "always": {"confirm": ["enter", "space", "padA"], "cancel": ["esc", "padB", "padStart"], "bag": ["i", "padR2"], "odd": ["nokey"]},
        "menu": {"tabNext": ["e", "padR1"]}})");
    cControls l_oC;
    l_oC.f_Load(l_jMap);
    const int l_iForward = l_oC.f_Index("forward"), l_iCamera = l_oC.f_Index("camera"), l_iMap = l_oC.f_Index("map"), l_iGuard = l_oC.f_Index("guard"), l_iUltimate = l_oC.f_Index("ultimate"),
              l_iConfirm = l_oC.f_Index("confirm"), l_iCancel = l_oC.f_Index("cancel"), l_iBag = l_oC.f_Index("bag");
    CHECK(l_iForward >= 0 && l_iGuard >= 0 && l_oC.f_Index("nothing") == -1, "the actions by name");
    CHECK(l_oC.f_KeysOf(l_iForward, false) == tKeys({"up", "w", "kp8"}) && l_oC.f_KeysOf(l_iForward, true) == tKeys({"padUp"}), "keyboard and gamepad apart");
    CHECK(l_oC.f_KeysOf(l_oC.f_Index("odd"), false).empty(), "an unknown name is left out");
    CHECK(l_oC.f_PlayerJson().empty(), "nothing changed: nothing saved");

    // a free key: it takes the place of the old ones; the fixed one stays
    int l_iRev = l_oC.f_Revision();
    CHECK(l_oC.f_Bind(l_iForward, "t").m_eDone == eControlBind::Bound && l_oC.f_KeysOf(l_iForward, false) == tKeys({"up", "t"}), "a new key beside the arrow");
    CHECK(l_oC.f_KeysOf(l_iForward, true) == tKeys({"padUp"}), "the gamepad's stays");
    CHECK(l_oC.f_Revision() != l_iRev, "the change is told");
    // g walks (the camera) and fights (the ultimate): different places, no clash
    CHECK(l_oC.f_Bind(l_iGuard, "g").m_eDone == eControlBind::Swapped && l_oC.f_KeysOf(l_iUltimate, false) == tKeys({"f"}), "two in the fight change places");
    CHECK(l_oC.f_KeysOf(l_iCamera, false) == tKeys({"g"}), "the walk's keeps its key");
    // an "always" action meets both
    const sControlBound l_oB = l_oC.f_Bind(l_iBag, "m");
    CHECK(l_oB.m_eDone == eControlBind::Swapped && l_oB.m_iOther == l_iMap && l_oC.f_KeysOf(l_iMap, false) == tKeys({"i"}), "the bag and the map change places");
    // the pad: A and B change places, Start stays with cancel
    CHECK(l_oC.f_Bind(l_iConfirm, "padB").m_eDone == eControlBind::Swapped && l_oC.f_KeysOf(l_iConfirm, true) == tKeys({"padB"}), "confirm on B");
    CHECK(l_oC.f_KeysOf(l_iCancel, true) == tKeys({"padStart"}) || l_oC.f_KeysOf(l_iCancel, true) == tKeys({"padStart", "padA"}), "cancel keeps a button");
    // the fixed keys, and a name that is no key
    CHECK(l_oC.f_Bind(l_iBag, "enter").m_eDone == eControlBind::Fixed && l_oC.f_KeysOf(l_iBag, false) == tKeys({"m"}), "Enter cannot be given away");
    CHECK(l_oC.f_Bind(l_iBag, "f13").m_eDone == eControlBind::Unknown, "no such key");
    CHECK(l_oC.f_Bind(l_iBag, "m").m_eDone == eControlBind::Bound && l_oC.f_KeysOf(l_iBag, false) == tKeys({"m"}), "its own key again: nothing changes");

    // saved and read again
    const nlohmann::json l_jSaved = l_oC.f_PlayerJson();
    CHECK(l_jSaved.contains("bag") && !l_jSaved.contains("camera"), "only the changed ones are saved");
    cControls l_oD;
    l_oD.f_Load(l_jMap);
    l_oD.f_LoadPlayer(l_jSaved);
    for (size_t l_nI = 0; l_nI < l_oC.f_Actions().size(); l_nI++)
        for (bool l_bPad : {false, true}) CHECK(l_oD.f_KeysOf((int)l_nI, l_bPad) == l_oC.f_KeysOf((int)l_nI, l_bPad), "read back as saved");
    l_oD.f_LoadPlayer(nlohmann::json::parse(R"({"confirm": ["x"], "tabNext": ["z"], "bag": 3})"));
    CHECK(l_oD.f_KeysOf(l_iConfirm, false) == tKeys({"enter", "x"}), "a file without the fixed key: it is still there");
    CHECK(l_oD.f_KeysOf(l_oD.f_Index("tabNext"), false) == tKeys({"e"}) && l_oD.f_KeysOf(l_iBag, false) == tKeys({"i"}), "a list's own keys and a broken row: the defaults");
    l_oD.f_Reset();
    CHECK(l_oD.f_PlayerJson().empty(), "reset: as made");
    std::printf(g_iFail ? "controls_test: %d failures\n" : "controls_test: OK\n", g_iFail);
    return g_iFail ? 1 : 0;
}
