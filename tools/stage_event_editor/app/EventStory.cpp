// EventStory.cpp -- the event editor's "Story flow" tab: which story to show, its bar, and the graph (StoryGraph.h).
#include "EventEditor.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QVBoxLayout>

using stage::Json;

namespace {
QString f_Q(const std::string& l_strS) { return QString::fromStdString(l_strS); }
}

QWidget* cEventEditor::f_StoryPane() {
    stage::cStoryFlow l_oFlow(m_oP);
    const std::string l_strSel = m_oP.f_Ev(m_oP.m_strSelected) ? m_oP.m_strSelected : std::string();
    // the story follows the selected event, unless the event was picked in the graph itself (a neighbour of the story)
    if (l_strSel.empty()) { if (m_oStory.m_strStory.empty()) m_oStory.m_strStory = stage::cStoryFlow::m_pszMain; }
    else if (l_strSel != m_strStoryPicked && !l_oFlow.f_InStory(l_strSel, m_oStory.m_strStory)) {
        const std::string l_strStory = l_oFlow.f_StoryOf(l_strSel);
        if (l_strStory != m_oStory.m_strStory || (l_strStory.empty() && m_oStory.m_strShown != l_strSel)) m_oStory.m_bPlaced = false;
        m_oStory.m_strStory = l_strStory;
    }
    l_oFlow.f_Build(m_oStory.m_strStory, l_strSel);

    auto* l_pW = new QWidget;
    auto* l_pV = new QVBoxLayout(l_pW);
    l_pV->setContentsMargins(0, 0, 0, 0);
    l_pV->setSpacing(4);
    auto* l_pH = new QHBoxLayout;
    l_pH->addWidget(new QLabel(tr("Story")));
    auto* l_pStories = new QComboBox;
    if (m_oStory.m_strStory.empty()) l_pStories->addItem(tr("(this event belongs to no story)"), QString());
    for (const std::string& l_strS : l_oFlow.f_Stories()) {
        int l_iN = 0;
        for (const Json& l_jE : m_oP.m_jS["events"]) l_iN += l_oFlow.f_InStory(l_jE["id"].get<std::string>(), l_strS) ? 1 : 0;
        QString l_oName = f_Q(l_strS);
        for (const Json& l_jC : m_oP.m_jStories) if (l_jC.value("id", std::string()) == l_strS && l_jC.contains("name")) l_oName = f_L(l_jC["name"]);
        l_pStories->addItem(QStringLiteral("%1 (%2)").arg(l_oName).arg(l_iN), f_Q(l_strS));
    }
    l_pStories->setMinimumContentsLength(8);
    l_pStories->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    l_pStories->setMinimumWidth(170);
    l_pStories->setCurrentIndex(std::max(0, l_pStories->findData(f_Q(m_oStory.m_strStory))));
    connect(l_pStories, &QComboBox::activated, this, [this, l_pStories](int l_iI) { f_OpenStory(l_pStories->itemData(l_iI).toString().toStdString()); });
    l_pH->addWidget(l_pStories);

    cStoryGraph::sData l_oData;
    l_oData.m_pFlow = &l_oFlow;
    l_oData.m_strSelected = l_strSel;
    l_oData.m_fnLook = [this](const std::string& l_strId) { return f_StoryLook(l_strId); };
    l_oData.m_fnOnSelect = [this](const std::string& l_strId) { m_strStoryPicked = l_strId; f_Select(l_strId); };
    l_oData.m_fnOnOpenStory = [this](const std::string& l_strId) { m_strStoryPicked.clear(); f_Select(l_strId); };
    auto* l_pG = new cStoryGraph(l_oData, m_oStory);
    m_pStoryView = l_pG;

    auto* l_pFit = new QPushButton(tr("Whole story (F)"));
    connect(l_pFit, &QPushButton::clicked, l_pG, [l_pG] { l_pG->f_Fit(); });
    l_pH->addWidget(l_pFit);
    auto* l_pBig = new QPushButton(tr("Large view"));
    l_pBig->setCheckable(true);
    l_pBig->setChecked(m_bStoryLarge);
    l_pBig->setToolTip(tr("Hides the event's form, so the graph has the whole height"));
    connect(l_pBig, &QPushButton::toggled, this, [this](bool l_bOn) {
        m_bStoryLarge = l_bOn;
        const int l_iH = m_pSplit->height();
        m_pSplit->setSizes(l_bOn ? QList<int>{0, l_iH} : QList<int>{l_iH * 3 / 5, l_iH * 2 / 5});
    });
    l_pH->addWidget(l_pBig);
    auto* l_pKey = new QLabel(tr("<span style='color:#ffd24c'>━▶</span> leads to &nbsp; <span style='color:#a2a9b4'>━▶</span> next on the way up &nbsp; dashed box: another story (double-click opens it)"));
    l_pKey->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);   // a narrow window cuts the key, not the graph
    l_pKey->setToolTip(l_pKey->text());
    l_pH->addWidget(l_pKey, 1);
    l_pV->addLayout(l_pH);
    l_pV->addWidget(l_pG, 1);
    return l_pW;
}

cStoryGraph::sLook cEventEditor::f_StoryLook(const std::string& l_strId) const {
    cStoryGraph::sLook l_oLook;
    const Json* l_pE = m_oP.f_Ev(l_strId);
    if (!l_pE) return l_oLook;
    l_oLook.m_oTitle = f_L(m_oP.f_Text((*l_pE)["title"].get<std::string>()));
    if (l_oLook.m_oTitle.isEmpty()) l_oLook.m_oTitle = f_Q(l_strId);
    const std::string l_strKind = (*l_pE)["kind"].get<std::string>(), l_strOn = (*l_pE)["trigger"].value("on", std::string("step"));
    const QString l_oKind = f_Q(m_oP.f_KindName(l_strKind, f_Lang().toStdString()));
    QStringList l_oWhere;
    for (const std::string& l_strP : m_oP.f_PlacesOf(l_strId)) l_oWhere << (l_strP == stage::g_pszDungeonPlace ? tr("Dungeon tower (random)") : f_Q(l_strP));
    if (l_strOn == "talk") {
        const std::string l_strNpc = (*l_pE)["trigger"].value("npc", std::string());
        const auto l_itN = m_oP.m_mapNpcPlaces.find(l_strNpc);
        l_oWhere = {(l_itN == m_oP.m_mapNpcPlaces.end() ? QString() : f_Q(l_itN->second.front()) + QLatin1Char(' ')) + QStringLiteral("💬 ") + f_Q(l_strNpc)};
    } else if (l_strOn == "varChanged") l_oWhere = {tr("by itself")};
    if (l_oWhere.size() > 3) l_oWhere = l_oWhere.mid(0, 3) << QStringLiteral("…");
    l_oLook.m_oSub = l_oWhere.join(QLatin1Char(' ')) + QStringLiteral(" · ") + (l_oKind.isEmpty() ? f_Q(l_strKind) : l_oKind);
    l_oLook.m_oColor = QColor(f_Q(m_oP.f_KindColor(l_strKind)));
    return l_oLook;
}

// a story picked in the bar: its first event is selected
void cEventEditor::f_OpenStory(const std::string& l_strStory) {
    stage::cStoryFlow l_oFlow(m_oP);
    l_oFlow.f_Build(l_strStory, std::string());
    m_oStory.m_strStory = l_strStory;
    m_oStory.m_bPlaced = false;
    for (const stage::sFlowNode& l_oN : l_oFlow.f_Nodes()) if (l_oN.m_bMember) { m_strStoryPicked = l_oN.m_strId; f_Select(l_oN.m_strId); return; }
}
