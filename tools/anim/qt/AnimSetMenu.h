// AnimSetMenu.h -- File > Animation Set (docs/engine/05_ANIMATION.md "Animation sets"): open, import, edit and save the
// character and the weapons that make one animation (AnimSetView.h).
#pragma once

#include <QString>

#include "AnimSetView.h"

class QMenu;
class QWidget;
class cAnimEditor;

namespace animsetmenu {

// The submenu, under the editor's File menu.
void f_Install(QMenu* l_pFile, cAnimEditor* l_pEditor, QWidget* l_pHost);
// Opens the set at `path`: its file for `role` as the document, the others around it. False and `error` when it cannot
// (the document is left as it was when the set itself cannot be read). Asks nothing: the caller saves first.
bool f_OpenSet(cAnimEditor* l_pEditor, const QString& l_oPath, cAnimSetView::eRole l_eRole, QString* l_pError);
// Another file of the open set as the document (the one open now is saved first, or kept, as the user says).
bool f_EditRole(cAnimEditor* l_pEditor, cAnimSetView::eRole l_eRole, QString* l_pError);
// anim_editor --headless set x.animset: reads it and its files; the character has `hand` (and `hand_far` with a
// far-hand weapon) in every clip, each weapon has its idle. Exit 0 ok, 2 a problem (printed), 3 usage.
int f_HeadlessCheck(const QString& l_oPath);

}  // namespace animsetmenu
