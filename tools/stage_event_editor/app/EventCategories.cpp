// EventCategories.cpp -- the event editor's category list: which categories are picked, the list of their events by floor
// (in place of the folders), and the categories of the selected event in its form. The buttons are CategoryPanel.h.
#include "EventEditor.h"

#include "CategoryPanel.h"
#include "EventWidgets.h"
#include "FlowLayout.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

using stage::Json;
using namespace EvUi;

void cEventEditor::f_PickCategory(const std::string& l_strId, bool l_bOn) {
    if (l_bOn) m_setCats.insert(l_strId);
    else m_setCats.erase(l_strId);
    f_ScheduleRender();
}

void cEventEditor::f_ShowCategories(const QStringList& l_oIds) {
    m_setCats.clear();
    for (const QString& l_oI : l_oIds) if (m_upCats && m_upCats->f_Category(l_oI.toStdString())) m_setCats.insert(l_oI.toStdString());
    f_ScheduleRender();
}

void cEventEditor::f_RenderCategories() {
    m_upCats = std::make_unique<stage::cEventCategories>(m_oP);
    m_pCats->f_Show(*m_upCats, m_setCats);
}

QString cEventEditor::f_CategoryName(const std::string& l_strId) const {
    const stage::sEventCategory* l_pC = m_upCats ? m_upCats->f_Category(l_strId) : nullptr;
    const QString l_oN = l_pC ? f_L(l_pC->m_jName) : QString();
    return l_oN.isEmpty() ? f_Q(l_strId) : l_oN;
}

QString cEventEditor::f_PickedNames() const {
    QStringList l_oNames;
    for (const stage::sCategoryGroup& l_oG : m_upCats->f_Groups())
        for (const stage::sEventCategory& l_oC : l_oG.m_vCategories) if (m_setCats.count(l_oC.m_strId)) l_oNames << f_L(l_oC.m_jName);
    return l_oNames.join(QStringLiteral(" + "));
}

// "F05  Grey Mask on the Stairs", from the lowest floor up; l_mapHits: the events the other filters leave
QTreeWidgetItem* cEventEditor::f_AddCategoryEvents(const std::map<std::string, QString>& l_mapHits) {
    QTreeWidgetItem* l_pSel = nullptr;
    for (const std::string& l_strId : m_upCats->f_Events(m_setCats)) {
        const auto l_itHit = l_mapHits.find(l_strId);
        if (l_itHit == l_mapHits.end()) continue;
        const cStoryGraph::sLook l_oLook = f_StoryLook(l_strId);
        const double l_dFloor = stage::f_FirstFloor(m_oP, *m_oP.f_Ev(l_strId));
        const QString l_oWhere = l_dFloor > 0 ? QStringLiteral("F%1").arg(int(l_dFloor), 2, 10, QLatin1Char('0')) : QStringLiteral("—");
        auto* l_pIt = new QTreeWidgetItem(m_pTree);
        l_pIt->setText(0, l_oWhere + QStringLiteral("  ") + l_oLook.m_oTitle);
        l_pIt->setForeground(0, l_oLook.m_oColor.lighter(130));
        l_pIt->setData(0, Qt::UserRole, f_Q(l_strId));
        QStringList l_oAll;
        for (const std::string& l_strC : m_upCats->f_Of(l_strId)) l_oAll << f_CategoryName(l_strC);
        l_pIt->setToolTip(0, f_Q(l_strId) + QStringLiteral("\n") + l_oLook.m_oSub + QStringLiteral("\n") + l_oAll.join(QStringLiteral(", ")));
        if (!l_itHit->second.isEmpty()) l_pIt->setText(1, tr("text") + QStringLiteral(": ") + l_itHit->second.left(40));
        if (l_strId == m_oP.m_strSelected) l_pSel = l_pIt;
    }
    return l_pSel;
}

// the event's categories in its form: a click shows the events that have it; the stories can be taken off and put on
QWidget* cEventEditor::f_CategoriesRow(const std::string& l_strEvId) {
    auto* l_pW = new QWidget;
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(0, 0, 0, 0);
    l_pV->setSpacing(3);
    l_pV->addWidget(f_Heading(tr("Categories (a click lists their events)")));
    auto* l_pChips = new QWidget;
    auto* l_pFlow = new cFlowLayout(l_pChips, 4);
    const auto l_fnSet = [this, l_strEvId](const std::string& l_strC, bool l_bOn) {
        const QString l_oLabel = (l_bOn ? tr("%1: into %2") : tr("%1: out of %2")).arg(f_Q(l_strEvId), f_CategoryName(l_strC));
        f_Edit(l_oLabel, [this, l_strEvId, l_strC, l_bOn] {
            if (Json* l_pE = m_oP.f_Ev(l_strEvId)) (*l_pE)["categories"] = stage::f_WithCategory(*m_upCats, (*l_pE)["categories"], l_strC, l_bOn);
        });
    };
    const std::vector<std::string>& l_vHas = m_upCats->f_Of(l_strEvId);
    for (const std::string& l_strC : l_vHas) {
        const stage::sEventCategory* l_pC = m_upCats->f_Category(l_strC);
        auto* l_pChip = f_Chip(f_CategoryName(l_strC), QColor(f_Q(l_pC->m_strColor)), l_pC->m_bHand ? f_L(l_pC->m_jNote) : tr("worked out from the event"));
        connect(l_pChip, &QToolButton::clicked, this, [this, l_strC] { f_ShowCategories({f_Q(l_strC)}); });
        if (!l_pC->m_bHand) { l_pFlow->addWidget(l_pChip); continue; }
        auto* l_pBox = new QWidget;
        auto* l_pH = new QHBoxLayout(l_pBox);
        l_pH->setContentsMargins(0, 0, 0, 0);
        l_pH->setSpacing(0);
        auto* l_pOff = new QToolButton;
        l_pOff->setText(QStringLiteral("✕"));
        l_pOff->setAutoRaise(true);
        l_pOff->setToolTip(tr("Take it out of %1").arg(f_CategoryName(l_strC)));
        connect(l_pOff, &QToolButton::clicked, this, [l_fnSet, l_strC] { l_fnSet(l_strC, false); });
        l_pH->addWidget(l_pChip);
        l_pH->addWidget(l_pOff);
        l_pFlow->addWidget(l_pBox);
    }
    auto* l_pAdd = new QPushButton(tr("+ Story"));
    auto* l_pMenu = new QMenu(l_pAdd);
    for (const stage::sCategoryGroup& l_oG : m_upCats->f_Groups())
        for (const stage::sEventCategory& l_oC : l_oG.m_vCategories) {
            if (!l_oC.m_bHand || m_upCats->f_HasAll(l_strEvId, {l_oC.m_strId})) continue;
            connect(l_pMenu->addAction(f_CategoryName(l_oC.m_strId)), &QAction::triggered, this, [l_fnSet, l_strC = l_oC.m_strId] { l_fnSet(l_strC, true); });
        }
    l_pAdd->setMenu(l_pMenu);
    l_pFlow->addWidget(l_pAdd);
    l_pV->addWidget(l_pChips);
    return l_pW;
}
