// CategoryPanel.cpp -- see CategoryPanel.h.
#include "CategoryPanel.h"

#include "EventWidgets.h"
#include "FlowLayout.h"

#include <QHBoxLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

using namespace EvUi;

namespace {
const char* const g_pszPickedText = "#14161a";
const char* const g_pszEmptyText = "#5b616b";
const char* const g_pszEmptyLine = "#2c3036";
}  // namespace

cCategoryPanel::cCategoryPanel(QWidget* l_pParent) : QWidget(l_pParent) {
    auto* l_pV = new QVBoxLayout(this);
    l_pV->setContentsMargins(0, 0, 0, 0);
    m_pArea = new QScrollArea;
    m_pArea->setWidgetResizable(true);
    m_pArea->setFrameShape(QFrame::NoFrame);
    m_pArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    l_pV->addWidget(m_pArea);
}

void cCategoryPanel::f_Show(const stage::cEventCategories& l_oC, const std::set<std::string>& l_setPicked) {
    const int l_iScroll = m_pArea->verticalScrollBar()->value();
    m_iButtons = 0;
    auto* l_pW = new QWidget;
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(0, 0, 4, 0);
    l_pV->setSpacing(3);
    for (const stage::sCategoryGroup& l_oG : l_oC.f_Groups()) l_pV->addWidget(f_Group(l_oG, l_oC, l_setPicked));
    l_pV->addStretch(1);
    m_pArea->setWidget(l_pW);
    QTimer::singleShot(0, this, [this, l_iScroll] { m_pArea->verticalScrollBar()->setValue(l_iScroll); });
}

QWidget* cCategoryPanel::f_Group(const stage::sCategoryGroup& l_oG, const stage::cEventCategories& l_oC, const std::set<std::string>& l_setPicked) {
    auto* l_pW = new QWidget;
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(0, 0, 0, 0);
    l_pV->setSpacing(2);
    auto* l_pChips = new QWidget;
    auto* l_pFlow = new cFlowLayout(l_pChips, 3);
    int l_iUsed = 0;
    for (const stage::sEventCategory& l_oX : l_oG.m_vCategories) {
        if (!l_oC.f_Count(l_oX.m_strId)) continue;   // no event at all has it
        l_pFlow->addWidget(f_Button(l_oX, l_oC.f_Count(l_oX.m_strId, l_setPicked), l_setPicked.count(l_oX.m_strId) > 0));
        l_iUsed++;
    }
    if (!l_iUsed) l_pFlow->addWidget(f_Muted(tr("nothing")));
    m_iButtons += l_iUsed;
    const bool l_bFolded = m_setFolded.count(l_oG.m_strId) > 0;
    const QString l_oName = m_fnWords ? m_fnWords(l_oG.m_jName) : f_Q(l_oG.m_strId);
    auto* l_pHead = new QToolButton;
    l_pHead->setAutoRaise(true);
    l_pHead->setStyleSheet(QStringLiteral("QToolButton { color:#8b929c; font-weight:600; border:none; padding:1px 0; }"));
    const auto l_fnFold = [this, l_pHead, l_pChips, l_oName, l_strId = l_oG.m_strId](bool l_bFold) {
        l_pHead->setText((l_bFold ? QStringLiteral("▸ ") : QStringLiteral("▾ ")) + l_oName);
        l_pChips->setVisible(!l_bFold);
        if (l_bFold) m_setFolded.insert(l_strId); else m_setFolded.erase(l_strId);
    };
    l_pV->addWidget(l_pHead);
    l_pV->addWidget(l_pChips);
    l_fnFold(l_bFolded);
    connect(l_pHead, &QToolButton::clicked, this, [this, l_fnFold, l_strId = l_oG.m_strId] { l_fnFold(!m_setFolded.count(l_strId)); });
    return l_pW;
}

QWidget* cCategoryPanel::f_Button(const stage::sEventCategory& l_oX, int l_iCount, bool l_bPicked) {
    auto* l_pB = new QToolButton;
    const QString l_oName = m_fnWords ? m_fnWords(l_oX.m_jName) : f_Q(l_oX.m_strId);
    const QString l_oNote = m_fnWords ? m_fnWords(l_oX.m_jNote) : QString();
    l_pB->setText(QStringLiteral("%1 %2").arg(l_oName).arg(l_iCount));
    l_pB->setToolTip((l_oNote.isEmpty() ? l_oName : l_oName + QStringLiteral(": ") + l_oNote) + QStringLiteral("  (") + f_Q(l_oX.m_strId) + QStringLiteral(")"));
    l_pB->setCheckable(true);
    l_pB->setChecked(l_bPicked);
    l_pB->setEnabled(l_bPicked || l_iCount > 0);
    const QString l_oColor = l_oX.m_strColor.empty() ? QStringLiteral("#8b929c") : f_Q(l_oX.m_strColor);
    l_pB->setStyleSheet(QStringLiteral("QToolButton { border:1px solid %1; border-radius:8px; padding:0 6px; }"
                                       "QToolButton:checked { background:%1; color:%2; font-weight:600; }"
                                       "QToolButton:disabled { border-color:%3; color:%4; }")
                            .arg(l_oColor, QLatin1String(g_pszPickedText), QLatin1String(g_pszEmptyLine), QLatin1String(g_pszEmptyText)));
    connect(l_pB, &QToolButton::toggled, this, [this, l_oId = f_Q(l_oX.m_strId)](bool l_bOn) { Q_EMIT f_Picked(l_oId, l_bOn); });
    return l_pB;
}
