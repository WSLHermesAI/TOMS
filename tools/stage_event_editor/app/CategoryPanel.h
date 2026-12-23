// CategoryPanel.h -- the event editor's category list (docs/gameplay/event_editor/09_STORY_LINES.md §5): a button for each
// category with its number of events, in groups that fold. Picking a second one narrows the first, so the numbers show
// what is left. It only shows and tells; the editor filters its events.
#pragma once

#include "event_categories.h"

#include <QWidget>

#include <functional>
#include <set>
#include <string>

class QScrollArea;

class cCategoryPanel : public QWidget {
    Q_OBJECT
public:
    explicit cCategoryPanel(QWidget* l_pParent = nullptr);

    std::function<QString(const nlohmann::ordered_json&)> m_fnWords;   // a {zh_TW, en} in the editor's language

    void f_Show(const stage::cEventCategories& l_oC, const std::set<std::string>& l_setPicked);
    int f_ButtonCount() const { return m_iButtons; }

signals:
    void f_Picked(const QString& l_oId, bool l_bOn);

private:
    QWidget* f_Group(const stage::sCategoryGroup& l_oG, const stage::cEventCategories& l_oC, const std::set<std::string>& l_setPicked);
    QWidget* f_Button(const stage::sEventCategory& l_oX, int l_iCount, bool l_bPicked);

    QScrollArea* m_pArea = nullptr;
    std::set<std::string> m_setFolded;   // groups
    int m_iButtons = 0;
};
