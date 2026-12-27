// menu_rows.h -- what the player menu's tabs list: the bag's and the gear's cells, an item's buttons, the Events tab's
// entries, the System tab's rows (game_ui_system.h).
#pragma once

#include <string>
#include <vector>

namespace toms {

// The Items tab's grid / the Equipment tab's grid, in display order.
struct sItemCell { enum eKind { Inv, Key, Gear } m_eKind; std::string m_strId; int m_iCount = 1; };
enum class eItemAction { Use, Equip, Unequip, Info, Drop };
struct sItemButton { eItemAction m_eAction; bool m_bEnabled; };
// The Events tab: chapters reached and missions accepted, in progress first.
// kind 0 chapter, 1 mission, 2 event. connected: the names of linked events ("？？？" for one not met yet).
struct sLogEntry { int m_iKind = 0; std::string m_strId, m_strTitle, m_strDesc; bool m_bDone = false; std::vector<std::string> m_vConnected; };
// The Main page's row order/count as a pure function of the two flags above (plus the three
// always-present rows) -- so draw and every input handler below call this ONE function instead
// of separately re-deriving "is Forge row 3 or row 4 this time," the same principle
// skillMenuOrder()/forgeMenuOrder() already apply to their own sub-pages.
enum class eMainMenuRow { Store, Save, Settings, Controls, Debug, Skills, Village, Forge, Fullscreen, GiveUp, BackToTitle };

}  // namespace toms
