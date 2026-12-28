// actor_form_build.cpp -- cActorForm's rows (actor_form.h): which field each one is, its limits and its words.
#include "actor_form.h"

#include "actor_boxes.h"
#include "actor_editor.h"
#include "game_names.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <type_traits>

namespace toms::next {

namespace {
QStringList f_List(const std::vector<std::string>& l_vNames) {
    QStringList l_vOut;
    for (const std::string& l_strN : l_vNames) l_vOut << QString::fromStdString(l_strN);
    return l_vOut;
}

QLabel* f_Soft() {
    auto* l_pL = new QLabel();
    l_pL->setWordWrap(true);
    l_pL->setForegroundRole(QPalette::PlaceholderText);
    l_pL->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return l_pL;
}
QFormLayout* f_Form(QWidget* l_pIn) {
    auto* l_pF = new QFormLayout(l_pIn);
    l_pF->setContentsMargins(8, 2, 0, 6);
    l_pF->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    return l_pF;
}
}  // namespace

cActorForm::cActorForm(cActorEditor& l_oEditor) : m_oEd(l_oEditor) {
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* l_pAll = new QWidget();
    auto* l_pV = new QVBoxLayout(l_pAll);
    l_pV->setContentsMargins(8, 6, 8, 6);
    f_BuildClip(l_pV);
    f_BuildWeapon(l_pV);
    f_BuildArrow(l_pV);
    f_BuildFighter(l_pV);
    l_pV->addStretch(1);
    setWidget(l_pAll);
    m_oEndEdit.setInterval(800);
    m_oEndEdit.setSingleShot(true);
    connect(&m_oEndEdit, &QTimer::timeout, this, [this] {
        if (QGuiApplication::mouseButtons() != Qt::NoButton) m_oEndEdit.start();   // still dragged
        else f_EndEdit();
    });
}

// ---- the kinds of row ----

QToolButton* cActorForm::f_Section(QVBoxLayout* l_pIn, const QString& l_oTitle, bool l_bOpen, QFormLayout*& l_pForm) {
    auto* l_pHead = new QToolButton();
    l_pHead->setText(l_oTitle);
    l_pHead->setAutoRaise(true);
    QFont l_oBold = l_pHead->font();
    l_oBold.setBold(true);
    l_pHead->setFont(l_oBold);
    l_pHead->setProperty("open", l_bOpen);
    l_pHead->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    l_pHead->setArrowType(l_bOpen ? Qt::DownArrow : Qt::RightArrow);
    l_pHead->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* l_pBody = new QWidget();
    l_pForm = f_Form(l_pBody);
    l_pBody->setVisible(l_bOpen);
    l_pHead->setProperty("body", QVariant::fromValue(l_pBody));
    connect(l_pHead, &QToolButton::clicked, this, [l_pHead, l_pBody] { const bool l_bOn = !l_pHead->property("open").toBool(); l_pHead->setProperty("open", l_bOn); l_pBody->setVisible(l_bOn); l_pHead->setArrowType(l_bOn ? Qt::DownArrow : Qt::RightArrow); });
    l_pIn->addWidget(l_pHead);
    l_pIn->addWidget(l_pBody);
    return l_pHead;
}

template <typename T>
cNumberBox* cActorForm::f_Number(QFormLayout* l_pForm, const QString& l_oLabel, const QString& l_oHelp, const sRange& l_oR, fnField<T> l_fnAt) {
    auto* l_pB = new cNumberBox(l_oR.m_dMin, l_oR.m_dMax, l_oR.m_dStep, l_oR.m_iDecimals, l_oR.m_oAfter);
    l_pB->setPrefix(l_oR.m_oBefore);
    auto* l_pL = new cDragLabel(l_oLabel, l_pB);
    l_pB->setToolTip(l_oHelp);
    l_pL->setToolTip(l_oHelp);
    l_pForm->addRow(l_pL, l_pB);
    l_pB->m_fnSet = [this, l_pB, l_fnAt](double l_dV) { f_Change(l_pB, [&](sActorDef& l_oD) { if (T* l_pT = l_fnAt(l_oD)) *l_pT = (T)l_dV; }); };
    m_vRows.push_back([l_pForm, l_pB, l_fnAt](sActorDef& l_oD) {
        const T* l_pT = l_fnAt(l_oD);
        l_pForm->setRowVisible(l_pB, l_pT != nullptr);
        if (l_pT) l_pB->f_Fill((double)*l_pT);
    });
    return l_pB;
}

void cActorForm::f_Three(QFormLayout* l_pForm, const QString& l_oLabel, const QString& l_oHelp, const sRange& l_oR, fnField<float> l_fnFirst) {
    auto* l_pRow = new QWidget();
    auto* l_pH = new QHBoxLayout(l_pRow);
    l_pH->setContentsMargins(0, 0, 0, 0);
    l_pH->setSpacing(3);
    const QString l_arrAxis[] = {QStringLiteral("x"), QStringLiteral("y"), QStringLiteral("z")};
    std::vector<cNumberBox*> l_vBoxes;
    for (int l_iI = 0; l_iI < 3; l_iI++) {
        auto* l_pB = new cNumberBox(l_oR.m_dMin, l_oR.m_dMax, l_oR.m_dStep, l_oR.m_iDecimals, l_oR.m_oAfter);
        l_pB->setButtonSymbols(QAbstractSpinBox::NoButtons);
        l_pB->setToolTip(l_oHelp);
        l_pB->m_fnSet = [this, l_pB, l_iI, l_fnFirst](double l_dV) { f_Change(l_pB, [&](sActorDef& l_oD) { if (float* l_pT = l_fnFirst(l_oD)) l_pT[l_iI] = (float)l_dV; }); };
        l_pH->addWidget(new cDragLabel(l_arrAxis[l_iI], l_pB));
        l_pH->addWidget(l_pB, 1);
        l_vBoxes.push_back(l_pB);
    }
    auto* l_pL = new QLabel(l_oLabel);
    l_pL->setToolTip(l_oHelp);
    l_pForm->addRow(l_pL, l_pRow);
    m_vRows.push_back([l_pForm, l_pRow, l_vBoxes, l_fnFirst](sActorDef& l_oD) {
        const float* l_pT = l_fnFirst(l_oD);
        l_pForm->setRowVisible(l_pRow, l_pT != nullptr);
        for (int l_iI = 0; l_pT && l_iI < 3; l_iI++) l_vBoxes[(size_t)l_iI]->f_Fill(l_pT[l_iI]);
    });
}

void cActorForm::f_Name(QFormLayout* l_pForm, const QString& l_oLabel, const QString& l_oHelp, std::function<std::vector<std::string>()> l_fnNames,
                        std::function<QString()> l_fnEmpty, fnField<std::string> l_fnAt) {
    auto* l_pB = new cNameBox();
    l_pB->setToolTip(l_oHelp);
    auto* l_pL = new QLabel(l_oLabel);
    l_pL->setToolTip(l_oHelp);
    l_pForm->addRow(l_pL, l_pB);
    l_pB->m_fnSet = [this, l_pB, l_fnAt](const QString& l_oTo) { f_Change(l_pB, [&](sActorDef& l_oD) { if (std::string* l_pT = l_fnAt(l_oD)) *l_pT = l_oTo.toStdString(); }); };
    m_vRows.push_back([l_pForm, l_pB, l_fnNames, l_fnEmpty, l_fnAt](sActorDef& l_oD) {
        const std::string* l_pT = l_fnAt(l_oD);
        l_pForm->setRowVisible(l_pB, l_pT != nullptr);
        if (l_pT) l_pB->f_Fill(f_List(l_fnNames()), l_fnEmpty ? l_fnEmpty() : QString(), QString::fromStdString(*l_pT));
    });
}

void cActorForm::f_Tick(QFormLayout* l_pForm, const QString& l_oLabel, const QString& l_oHelp, fnField<bool> l_fnAt) {
    auto* l_pB = new QCheckBox(l_oLabel);
    l_pB->setToolTip(l_oHelp);
    l_pForm->addRow(QString(), l_pB);
    connect(l_pB, &QCheckBox::toggled, this, [this, l_pB, l_fnAt](bool l_bOn) { f_Change(l_pB, [&](sActorDef& l_oD) { if (bool* l_pT = l_fnAt(l_oD)) *l_pT = l_bOn; }); });
    m_vRows.push_back([l_pForm, l_pB, l_fnAt](sActorDef& l_oD) {
        const bool* l_pT = l_fnAt(l_oD);
        l_pForm->setRowVisible(l_pB, l_pT != nullptr);
        if (l_pT) l_pB->setChecked(*l_pT);
    });
}

// ---- the clip that plays ----

void cActorForm::f_BuildClip(QVBoxLayout* l_pIn) {
    m_pTitle = new QLabel();
    QFont l_oBig = m_pTitle->font();
    l_oBig.setBold(true);
    m_pTitle->setFont(l_oBig);
    l_pIn->addWidget(m_pTitle);
    m_pClipPart = new QWidget();
    l_pIn->addWidget(m_pClipPart);
    auto* l_pV = new QVBoxLayout(m_pClipPart);
    l_pV->setContentsMargins(0, 0, 0, 0);

    auto* l_pNumbers = new QWidget();
    QFormLayout* l_pForm = f_Form(l_pNumbers);
    l_pV->addWidget(l_pNumbers);
    m_pBlow = new QCheckBox(tr("A blow lands"));
    m_pBlow->setToolTip(tr("The damage number, the hit effect and the monster's flinch come at this moment (and a monster's attack is started so that this moment is its hit)."));
    m_pBlowMs = new cNumberBox(0, 60000, 5, 0, tr(" ms"));
    connect(m_pBlow, &QCheckBox::toggled, this, [this](bool l_bOn) {
        f_Change(m_pBlow, [&](sActorDef& l_oD) { if (l_bOn) l_oD.m_mapHitMs[f_Clip()] = m_oEd.f_LengthMs() / 2; else l_oD.m_mapHitMs.erase(f_Clip()); });
    });
    m_pBlowMs->m_fnSet = [this](double l_dV) { f_Change(m_pBlowMs, [&](sActorDef& l_oD) { l_oD.m_mapHitMs[f_Clip()] = (int)l_dV; }); };
    l_pForm->addRow(m_pBlow, m_pBlowMs);
    m_pArrowRow = new QWidget();
    auto* l_pArrow = new QHBoxLayout(m_pArrowRow);
    l_pArrow->setContentsMargins(0, 0, 0, 0);
    m_pArrowLands = new QLabel();
    QPalette l_oRed = m_pArrowLands->palette();
    l_oRed.setColor(QPalette::WindowText, QColor(220, 70, 60));
    m_pArrowLands->setPalette(l_oRed);
    m_pUseArrow = new QPushButton(tr("Use that"));
    connect(m_pUseArrow, &QPushButton::clicked, this, [this] { f_Change(m_pUseArrow, [&](sActorDef& l_oD) { l_oD.m_mapHitMs[f_Clip()] = m_oEd.f_ArrowLandsMs(); }); });
    l_pArrow->addWidget(m_pArrowLands, 1);
    l_pArrow->addWidget(m_pUseArrow);
    l_pForm->addRow(m_pArrowRow);
    m_pStep = new cNumberBox(0, 5, 0.02, 2, tr(" m"));
    m_pStep->m_fnSet = [this](double l_dV) { f_Change(m_pStep, [&](sActorDef& l_oD) { if (l_dV > 0.0) l_oD.m_mapStepM[f_Clip()] = (float)l_dV; else l_oD.m_mapStepM.erase(f_Clip()); }); };
    l_pForm->addRow(new cDragLabel(tr("To the target and back"), m_pStep), m_pStep);

    m_pNoEvents = f_Soft();
    m_pNoEvents->setText(tr("Nothing is bound to this clip yet."));
    l_pV->addWidget(m_pNoEvents);
    m_pEvents = new QListWidget();
    m_pEvents->setUniformItemSizes(true);
    connect(m_pEvents, &QListWidget::currentRowChanged, this, [this](int l_iRow) {
        if (!m_bShowing && l_iRow >= 0) QTimer::singleShot(0, this, [this, l_iRow] { f_PickEvent(l_iRow); });   // (the list is filled again: not inside its own signal)
    });
    l_pV->addWidget(m_pEvents);
    f_BuildEvent(l_pV);

    auto* l_pAdd1 = new QHBoxLayout();
    auto* l_pAdd2 = new QHBoxLayout();
    auto l_fnAdd = [&](QHBoxLayout* l_pTo, const QString& l_oText, std::function<void()> l_fnDo) {
        auto* l_pB = new QPushButton(l_oText);
        l_pB->setToolTip(tr("At the time shown on the time line"));
        connect(l_pB, &QPushButton::clicked, this, l_fnDo);
        l_pTo->addWidget(l_pB);
        return l_pB;
    };
    l_fnAdd(l_pAdd1, tr("+ Effect"), [this] { f_AddEvent(actor_do::g_pszFx, actor_fx::g_pszWeaponRelease); });
    l_fnAdd(l_pAdd1, tr("+ Sound"), [this] { const std::vector<std::string> l_vS = m_oEd.f_SoundKeys(); f_AddEvent(actor_do::g_pszSound, l_vS.empty() ? std::string() : l_vS.front()); });
    m_pNock = l_fnAdd(l_pAdd2, tr("+ Arrow on the string"), [this] { f_AddEvent(actor_do::g_pszNock, std::string()); });
    m_pRelease = l_fnAdd(l_pAdd2, tr("+ Arrow away"), [this] { f_AddEvent(actor_do::g_pszRelease, std::string()); });
    l_pV->addLayout(l_pAdd1);
    l_pV->addLayout(l_pAdd2);
}

// The event picked in the list or on the time line
void cActorForm::f_BuildEvent(QVBoxLayout* l_pIn) {
    m_pEventPart = new QWidget();
    l_pIn->addWidget(m_pEventPart);
    QFormLayout* l_pForm = f_Form(m_pEventPart);
    // the picked one, when it is of that kind
    auto l_fnOf = [this](sActorDef& l_oD, const char* l_pszDo) { sActorEvent* l_pE = f_PickedIn(l_oD); return l_pE && l_pE->m_strDo == l_pszDo ? l_pE : nullptr; };
    auto l_fnFx = [l_fnOf](sActorDef& l_oD) { return l_fnOf(l_oD, actor_do::g_pszFx); };
    m_pEventMs = f_Number<int>(l_pForm, tr("At the moment"), QString(), {0, 60000, 5, 0, QString(), tr(" ms")}, [this](sActorDef& l_oD) { sActorEvent* l_pE = f_PickedIn(l_oD); return l_pE ? &l_pE->m_iMs : nullptr; });
    f_Name(l_pForm, tr("Effect played"), tr("\"@release\": the weapon's own effect for its level. The others are battle.particle's (the particle editor)."),
           [this] { return m_oEd.f_EffectNames(); }, nullptr, [l_fnFx](sActorDef& l_oD) { sActorEvent* l_pE = l_fnFx(l_oD); return l_pE ? &l_pE->m_strName : nullptr; });
    f_Name(l_pForm, tr("Sound played"), QString(), [this] { return m_oEd.f_SoundKeys(); }, nullptr,
           [l_fnOf](sActorDef& l_oD) { sActorEvent* l_pE = l_fnOf(l_oD, actor_do::g_pszSound); return l_pE ? &l_pE->m_strName : nullptr; });
    f_Name(l_pForm, tr("At the place"), QString(), [this] { return m_oEd.f_Actor() ? m_oEd.f_Actor()->f_Places() : std::vector<std::string>(); }, [] { return tr("(the fighter's usual place)"); },
           [l_fnFx](sActorDef& l_oD) { sActorEvent* l_pE = l_fnFx(l_oD); return l_pE ? &l_pE->m_strOn : nullptr; });
    f_Three(l_pForm, tr("Moved by"), tr("From that place, in its own directions; 1 is the fighter's height. Along a weapon is the second number."), {-2, 2, 0.005, 3, QString(), QString()},
            [l_fnFx](sActorDef& l_oD) { sActorEvent* l_pE = l_fnFx(l_oD); return l_pE ? &l_pE->m_v3At.x : nullptr; });
    f_Number<float>(l_pForm, tr("Size"), QString(), {0.05, 10, 0.01, 2, QStringLiteral("x "), QString()}, [l_fnFx](sActorDef& l_oD) { sActorEvent* l_pE = l_fnFx(l_oD); return l_pE ? &l_pE->m_fScale : nullptr; });
    f_Number<float>(l_pForm, tr("Turned"), QString(), {-360, 360, 1, 0, QString(), QStringLiteral("°")}, [l_fnFx](sActorDef& l_oD) { sActorEvent* l_pE = l_fnFx(l_oD); return l_pE ? &l_pE->m_fTurn : nullptr; });
    f_Tick(l_pForm, tr("Moves with it"), tr("Off: it stays where it started."), [l_fnFx](sActorDef& l_oD) { sActorEvent* l_pE = l_fnFx(l_oD); return l_pE ? &l_pE->m_bFollow : nullptr; });
    auto* l_pRow = new QWidget();
    auto* l_pH = new QHBoxLayout(l_pRow);
    l_pH->setContentsMargins(0, 0, 0, 0);
    m_pTry = new QPushButton(tr("Try it"));
    m_pRemove = new QPushButton(tr("Remove"));
    connect(m_pTry, &QPushButton::clicked, this, [this] { sActorDef l_oD = m_oEd.f_Def(); if (const sActorEvent* l_pE = f_PickedIn(l_oD)) m_oEd.f_Try(*l_pE); });
    connect(m_pRemove, &QPushButton::clicked, this, [this] {
        f_EndEdit();
        f_Change(m_pRemove, [this](sActorDef& l_oD) {
            if (!f_PickedIn(l_oD)) return;
            std::vector<sActorEvent>& l_vE = l_oD.m_mapEvents[f_Clip()];
            l_vE.erase(l_vE.begin() + m_iPicked);
            m_iPicked = -1;
        });
        f_EndEdit();
    });
    l_pH->addWidget(m_pTry);
    l_pH->addWidget(m_pRemove);
    l_pForm->addRow(l_pRow);
}

// ---- the weapon, the arrow, the fighter ----

void cActorForm::f_BuildWeapon(QVBoxLayout* l_pIn) {
    QFormLayout* l_pForm = nullptr;
    m_pWeaponHead = f_Section(l_pIn, tr("Weapon in the hand"), true, l_pForm);
    m_pHeld = f_Soft();
    l_pForm->addRow(m_pHeld);
    m_pAttach = new QComboBox();
    connect(m_pAttach, &QComboBox::activated, this, [this](int l_iAt) { f_EndEdit(); m_iAttach = l_iAt; f_Show(); });
    l_pForm->addRow(m_pAttach);
    auto l_fnBones = [this] {
        std::vector<std::string> l_vBones;
        if (m_oEd.f_Actor()) for (const std::string& l_strP : m_oEd.f_Actor()->f_Places()) if (l_strP.find(':') == std::string::npos) l_vBones.push_back(l_strP);
        return l_vBones;
    };
    f_Name(l_pForm, tr("Held by"), QString(), l_fnBones, nullptr, [this](sActorDef& l_oD) { sActorAttach* l_pA = f_AttachIn(l_oD); return l_pA ? &l_pA->m_strBone : nullptr; });
    f_Three(l_pForm, tr("Moved by"), tr("In the hand's own directions; 1 is the fighter's height."), {-1, 1, 0.002, 3, QString(), QString()},
            [this](sActorDef& l_oD) { sActorAttach* l_pA = f_AttachIn(l_oD); return l_pA ? &l_pA->m_v3At.x : nullptr; });
    f_Three(l_pForm, tr("Turned"), QString(), {-360, 360, 0.5, 1, QString(), QStringLiteral("°")}, [this](sActorDef& l_oD) { sActorAttach* l_pA = f_AttachIn(l_oD); return l_pA ? &l_pA->m_v3Turn.x : nullptr; });
    f_Number<float>(l_pForm, tr("Size"), QString(), {0.1, 5, 0.005, 3, QStringLiteral("x "), QString()}, [this](sActorDef& l_oD) { sActorAttach* l_pA = f_AttachIn(l_oD); return l_pA ? &l_pA->m_fScale : nullptr; });
}

void cActorForm::f_BuildArrow(QVBoxLayout* l_pIn) {
    QFormLayout* l_pForm = nullptr;
    m_pArrowHead = f_Section(l_pIn, tr("Arrow"), true, l_pForm);
    m_pArrowModel = f_Soft();
    l_pForm->addRow(m_pArrowModel);
    auto l_fnPlaces = [this] { return m_oEd.f_Actor() ? m_oEd.f_Actor()->f_Places() : std::vector<std::string>(); };
    auto l_fnFx = [this] { return m_oEd.f_EffectNames(); };
    auto l_fnNone = [] { return tr("(none)"); };
    f_Name(l_pForm, tr("Its end on"), QString(), l_fnPlaces, nullptr, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_strOn; });
    f_Name(l_pForm, tr("Points to"), QString(), l_fnPlaces, nullptr, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_strToward; });
    f_Three(l_pForm, tr("Moved by"), QString(), {-1, 1, 0.002, 3, QString(), QString()}, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_v3At.x; });
    f_Number<float>(l_pForm, tr("Size"), QString(), {0.1, 5, 0.005, 3, QStringLiteral("x "), QString()}, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_fScale; });
    f_Number<int>(l_pForm, tr("In the air"), QString(), {20, 3000, 5, 0, QString(), tr(" ms")}, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_iFlightMs; });
    f_Number<float>(l_pForm, tr("Height of its arc"), QString(), {0, 3, 0.01, 2, QString(), tr(" m")}, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_fArc; });
    f_Name(l_pForm, tr("Trail effect"), QString(), l_fnFx, l_fnNone, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_strTrailFx; });
    f_Number<int>(l_pForm, tr("Between trails"), QString(), {5, 500, 1, 0, QString(), tr(" ms")}, [](sActorDef& l_oD) { return l_oD.m_oShot.m_strTrailFx.empty() ? nullptr : &l_oD.m_oShot.m_iTrailEveryMs; });
    f_Name(l_pForm, tr("Effect as it lands"), tr("Besides the weapon's own hit effect, which comes with the damage number."), l_fnFx, l_fnNone, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_strHitFx; });
    f_Name(l_pForm, tr("Sound as it lands"), QString(), [this] { return m_oEd.f_SoundKeys(); }, l_fnNone, [](sActorDef& l_oD) { return &l_oD.m_oShot.m_strHitSound; });
}

void cActorForm::f_BuildFighter(QVBoxLayout* l_pIn) {
    QFormLayout* l_pForm = nullptr;
    f_Section(l_pIn, tr("The whole fighter"), false, l_pForm);
    m_pModel = f_Soft();
    l_pForm->addRow(m_pModel);
    f_Number<int>(l_pForm, tr("From clip to clip"), QString(), {0, 1000, 5, 0, QString(), tr(" ms")}, [](sActorDef& l_oD) { return &l_oD.m_iBlendMs; });
    f_Number<float>(l_pForm, tr("Size"), QString(), {0.1, 5, 0.005, 3, QStringLiteral("x "), QString()}, [](sActorDef& l_oD) { return &l_oD.m_fScale; });
    f_Number<float>(l_pForm, tr("Turned"), QString(), {-180, 180, 0.5, 1, QString(), QStringLiteral("°")}, [](sActorDef& l_oD) { return &l_oD.m_fTurn; });
    f_Number<int>(l_pForm, tr("Fades when dead"), QString(), {0, 5000, 10, 0, QString(), tr(" ms")}, [](sActorDef& l_oD) { return &l_oD.m_iFadeMs; });
    f_Name(l_pForm, tr("Usual effect place"), QString(), [this] { return m_oEd.f_Actor() ? m_oEd.f_Actor()->f_Places() : std::vector<std::string>(); }, nullptr,
           [this](sActorDef& l_oD) { return m_oEd.f_Actor() ? &l_oD.m_strFxAt : nullptr; });
    m_pLoops = new QCheckBox();
    connect(m_pLoops, &QCheckBox::toggled, this, [this](bool l_bOn) {
        f_Change(m_pLoops, [&](sActorDef& l_oD) {
            const std::string l_strClip = f_Clip();
            l_oD.m_vLoops.erase(std::remove(l_oD.m_vLoops.begin(), l_oD.m_vLoops.end(), l_strClip), l_oD.m_vLoops.end());
            if (l_bOn) l_oD.m_vLoops.push_back(l_strClip);
        });
    });
    l_pForm->addRow(m_pLoops);
}

}  // namespace toms::next
