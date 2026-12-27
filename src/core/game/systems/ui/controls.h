// controls.h -- which key and which gamepad button does what (docs/gameplay/46_CONTROLS.md; the owner, 2026-12-26: "playable
// with a gamepad, the keyboard's keys can be set, playable by touch").
//
// The actions and their default keys come from data/keymap.json; the player's own from settings.json "controls". Keys are
// names ("w", "kp8", "padA"); one that starts with "pad" is a gamepad's. The game's window turns names into real keys and
// asks this object which action each belongs to.
//
// Pure logic: no window, no drawing. The owner's rules:
//   - a key does one thing in one place: given to another action, the two change places;
//   - the "fixed" keys (the arrows, Enter, Esc, the pad's cross and Start) stay with their action, so nobody locks himself out.
#pragma once

#include "json_fwd.h"

#include <map>
#include <string>
#include <vector>

namespace toms {

enum class eControlPlace { Walk, Battle, Always, Menu };   // where it counts (Menu: a list's own keys, not offered for change)

struct sControlAction {
    std::string m_strId;               // toms::walk_action or toms::control
    eControlPlace m_ePlace = eControlPlace::Always;
    std::vector<std::string> m_vDefault, m_vKeys;   // keyboard and gamepad together
};

enum class eControlBind { Bound, Swapped, Fixed, Unknown };   // Swapped: m_iOther has this action's old key now

struct sControlBound {
    eControlBind m_eDone = eControlBind::Bound;
    int m_iOther = -1;
};

class cControls {
public:
    void f_Load(const nlohmann::json& l_jKeyMap);          // data/keymap.json: the actions, their defaults
    void f_LoadPlayer(const nlohmann::json& l_jPlayer);    // settings.json "controls"
    nlohmann::json f_PlayerJson() const;                   // only what differs from the defaults
    void f_Reset();                                        // every key as made

    const std::vector<sControlAction>& f_Actions() const { return m_vActions; }
    int f_Index(const std::string& l_strId) const;         // -1: no such action
    std::vector<std::string> f_KeysOf(int l_iAction, bool l_bPad) const;
    sControlBound f_Bind(int l_iAction, const std::string& l_strKey);
    int f_Revision() const { return m_iRevision; }         // changes with every change of a key

    static bool f_IsPad(const std::string& l_strKey) { return l_strKey.rfind("pad", 0) == 0; }
    static bool f_Known(const std::string& l_strKey);      // a key an action may have
    static const std::vector<std::string>& f_Names();      // all of them
    std::string f_Label(const std::string& l_strKey) const;   // as the player reads it

private:
    bool f_IsFixed(const std::string& l_strKey) const;
    static bool f_Meet(eControlPlace l_eA, eControlPlace l_eB);   // both can be asked for at the same time
    bool f_FreeFor(int l_iAction, const std::string& l_strKey) const;

    std::vector<sControlAction> m_vActions;
    std::vector<std::string> m_vFixed;
    std::map<std::string, std::string> m_mapLabels;
    int m_iRevision = 0;
};

}  // namespace toms
