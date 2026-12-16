// symbol_build.cpp -- the Symbols tab's widgets and what each does (bed_symbols.h): the list and the canvas, the points'
// table and its tools, the staff's level rows.
#include "bed_symbols.h"
#include "symbol_canvas.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <initializer_list>

namespace bed {

void cSymbolEditor::f_BuildUi() {
    auto* l_pV = new QVBoxLayout(this);
    f_BuildList(l_pV);
    f_BuildPoints(l_pV);
    f_BuildRows(l_pV);
}

// the symbols, and the canvas
void cSymbolEditor::f_BuildList(QVBoxLayout* l_pV) {
    auto* l_pTop = new QHBoxLayout();
    m_pList = new QListWidget();
    m_pList->setMaximumWidth(150);
    auto* l_pSide = new QVBoxLayout();
    l_pSide->addWidget(new QLabel(tr("<b>Symbols</b>")));
    l_pSide->addWidget(m_pList, 1);
    auto* l_pNew = new QPushButton(tr("New"));
    auto* l_pDup = new QPushButton(tr("Duplicate"));
    auto* l_pDel = new QPushButton(tr("Delete"));
    m_pId = new QLineEdit();
    m_pId->setToolTip(tr("Its name (Enter renames it; the level rows follow)."));
    l_pSide->addWidget(m_pId);
    l_pSide->addWidget(l_pNew);
    l_pSide->addWidget(l_pDup);
    l_pSide->addWidget(l_pDel);
    l_pTop->addLayout(l_pSide);

    auto* l_pMid = new QVBoxLayout();
    auto* l_pBar = new QHBoxLayout();
    m_pMode = new QComboBox();
    m_pMode->addItem(tr("edit: circles"));
    m_pMode->addItem(tr("edit: curve"));
    m_pPlay = new QPushButton(tr("▶ Play"));
    m_pPlay->setCheckable(true);
    m_pPlay->setToolTip(tr("The circles light at their times; a dot runs along the curve."));
    m_pLoop = new QCheckBox(tr("loop"));
    l_pBar->addWidget(m_pMode);
    l_pBar->addWidget(m_pPlay);
    l_pBar->addWidget(m_pLoop);
    l_pBar->addStretch(1);
    l_pMid->addLayout(l_pBar);
    m_pCanvas = new cSymbolCanvas(this);
    l_pMid->addWidget(m_pCanvas, 1);
    m_pInfo = new QLabel();
    m_pInfo->setWordWrap(true);
    l_pMid->addWidget(m_pInfo);
    l_pTop->addLayout(l_pMid, 1);
    l_pV->addLayout(l_pTop, 3);

    connect(m_pList, &QListWidget::currentTextChanged, this, [this](const QString& l_oId) { if (!m_bFilling && !l_oId.isEmpty()) f_SelectSymbol(l_oId); });
    connect(m_pMode, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int l_iI) {
        m_eMode = l_iI == 1 ? eMode::Curve : eMode::Circles;
        m_iSelected = -1;
        f_FillTable();
        m_pCanvas->update();
    });
    connect(m_pPlay, &QPushButton::toggled, this, [this](bool l_bOn) {
        m_dPlayMs = l_bOn ? 0.0 : -1.0;
        if (l_bOn) m_pTimer->start(); else m_pTimer->stop();
        m_pCanvas->update();
    });
    connect(l_pNew, &QPushButton::clicked, this, &cSymbolEditor::f_NewSymbol);
    connect(l_pDup, &QPushButton::clicked, this, &cSymbolEditor::f_DuplicateSymbol);
    connect(l_pDel, &QPushButton::clicked, this, &cSymbolEditor::f_DeleteSymbol);
    connect(m_pId, &QLineEdit::editingFinished, this, &cSymbolEditor::f_RenameSymbol);
}

// the points' table and the tools
void cSymbolEditor::f_BuildPoints(QVBoxLayout* l_pV) {
    auto* l_pBottom = new QHBoxLayout();
    m_pTable = new QTableWidget(0, 3);
    m_pTable->setHorizontalHeaderLabels({tr("x (0..1)"), tr("y (0..1)"), tr("time ms")});
    m_pTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_pTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTable->setToolTip(tr("The points in order (the circles' tap order, or the curve's): each place and when it comes."));
    l_pBottom->addWidget(m_pTable, 2);

    auto* l_pTools = new QVBoxLayout();
    auto* l_pTimeBox = new QGroupBox(tr("Times"));
    auto* l_pTf = new QFormLayout(l_pTimeBox);
    m_pTotalMs = new QSpinBox();
    m_pTotalMs->setRange(0, 20000);
    m_pTotalMs->setSingleStep(100);
    m_pTotalMs->setValue(1500);
    m_pTotalMs->setSuffix(QStringLiteral(" ms"));
    auto* l_pByDist = new QPushButton(tr("By distance (even speed)"));
    auto* l_pByIndex = new QPushButton(tr("By index (even steps)"));
    l_pTf->addRow(tr("first to last"), m_pTotalMs);
    l_pTf->addRow(l_pByDist);
    l_pTf->addRow(l_pByIndex);
    l_pTools->addWidget(l_pTimeBox);

    auto* l_pCurveBox = new QGroupBox(tr("Curve"));
    auto* l_pCf = new QFormLayout(l_pCurveBox);
    m_pLod = new QSpinBox();
    m_pLod->setRange(1, 6);
    m_pLod->setValue(3);
    m_pLod->setToolTip(tr("Smoothing: each step cuts every corner (as the FM79979 curve's LOD). 1: straight lines."));
    m_pSampleN = new QSpinBox();
    m_pSampleN->setRange(2, 12);
    m_pSampleN->setValue(6);
    auto* l_pSample = new QPushButton(tr("Circles from the curve"));
    l_pSample->setToolTip(tr("N circles evenly along the curve, each with the curve's time where it sits (replaces the circles)."));
    l_pCf->addRow(tr("LOD"), m_pLod);
    l_pCf->addRow(tr("circles"), m_pSampleN);
    l_pCf->addRow(l_pSample);
    l_pTools->addWidget(l_pCurveBox);

    auto* l_pShapeBox = new QGroupBox(tr("Order and flips"));
    auto* l_pSv = new QVBoxLayout(l_pShapeBox);
    auto* l_pReverse = new QPushButton(tr("Reverse the order"));
    l_pReverse->setToolTip(tr("The points run the other way; the times stay (the same rhythm)."));
    auto* l_pMirror = new QPushButton(tr("Mirror left-right"));
    auto* l_pClear = new QPushButton(tr("Clear"));
    m_pRotate = new QCheckBox(tr("rotate: may start at any point"));
    m_pReverse = new QCheckBox(tr("reverse: may run backwards"));
    m_pMirror = new QCheckBox(tr("mirror: may flip left-right"));
    for (QWidget* l_pW : std::initializer_list<QWidget*>{l_pReverse, l_pMirror, l_pClear, m_pRotate, m_pReverse, m_pMirror}) l_pSv->addWidget(l_pW);
    l_pTools->addWidget(l_pShapeBox);
    l_pBottom->addLayout(l_pTools, 1);
    l_pV->addLayout(l_pBottom, 2);

    connect(m_pLod, qOverload<int>(&QSpinBox::valueChanged), this, [this] { f_Commit(); m_pCanvas->update(); });
    for (QCheckBox* l_pC : {m_pRotate, m_pReverse, m_pMirror}) connect(l_pC, &QCheckBox::toggled, this, [this] { if (!m_bFilling) f_Commit(); });
    connect(m_pTable, &QTableWidget::cellChanged, this, &cSymbolEditor::f_TableEdited);
    connect(m_pTable, &QTableWidget::currentCellChanged, this, [this](int l_iRow) { if (!m_bFilling) { m_iSelected = l_iRow; m_pCanvas->update(); } });
    connect(l_pByDist, &QPushButton::clicked, this, [this] {
        f_Times() = f_TimesByDistance(f_Points(), (double)m_pTotalMs->value());
        f_Edited();
    });
    connect(l_pByIndex, &QPushButton::clicked, this, [this] {
        f_Times() = f_TimesByIndex(f_Points().size(), (double)m_pTotalMs->value());
        f_Edited();
    });
    connect(l_pSample, &QPushButton::clicked, this, &cSymbolEditor::f_CirclesFromCurve);
    connect(l_pReverse, &QPushButton::clicked, this, [this] { std::reverse(f_Points().begin(), f_Points().end()); f_Edited(); });
    connect(l_pMirror, &QPushButton::clicked, this, [this] { for (sSymPoint& l_oP : f_Points()) l_oP.m_dX = 1.0 - l_oP.m_dX; f_Edited(); });
    connect(l_pClear, &QPushButton::clicked, this, [this] { f_Points().clear(); f_Times().clear(); m_iSelected = -1; f_Edited(); });
}

// the staff's level rows, Save and Try
void cSymbolEditor::f_BuildRows(QVBoxLayout* l_pV) {
    l_pV->addWidget(new QLabel(tr("<b>The staff by level</b> (a row sets what it has; a level takes the rows up to it): "
                                  "chance % a symbol at all, symbols with weights (\"ring5:3, star5:2, A5:1\")")));
    m_pRows = new QTableWidget(0, 3);
    m_pRows->setHorizontalHeaderLabels({tr("lv"), tr("chance %"), tr("symbols")});
    m_pRows->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_pRows->setMaximumHeight(170);
    l_pV->addWidget(m_pRows, 1);
    auto* l_pRowBar = new QHBoxLayout();
    auto* l_pAddRow = new QPushButton(tr("+ Row"));
    auto* l_pDelRow = new QPushButton(tr("− Row"));
    auto* l_pSave = new QPushButton(tr("Save circle_symbols.json"));
    l_pSave->setStyleSheet(QStringLiteral("font-weight: bold;"));
    auto* l_pTry = new QPushButton(tr("Try in the battle"));
    l_pTry->setToolTip(tr("The test battle with the staff, every attack showing this symbol (its circles and times; not saved)."));
    auto* l_pStop = new QPushButton(tr("Stop trying"));
    for (QWidget* l_pW : std::initializer_list<QWidget*>{l_pAddRow, l_pDelRow}) l_pRowBar->addWidget(l_pW);
    l_pRowBar->addStretch(1);
    for (QWidget* l_pW : std::initializer_list<QWidget*>{l_pTry, l_pStop, l_pSave}) l_pRowBar->addWidget(l_pW);
    l_pV->addLayout(l_pRowBar);

    connect(l_pAddRow, &QPushButton::clicked, this, [this] {
        const int l_iR = m_pRows->rowCount();
        m_pRows->insertRow(l_iR);
        m_pRows->setItem(l_iR, 0, new QTableWidgetItem(QString::number(l_iR ? m_pRows->item(l_iR - 1, 0)->text().toInt() + 2 : 1)));
        for (int l_iC = 1; l_iC < 3; l_iC++) m_pRows->setItem(l_iR, l_iC, new QTableWidgetItem());
    });
    connect(l_pDelRow, &QPushButton::clicked, this, [this] { if (m_pRows->currentRow() >= 0) m_pRows->removeRow(m_pRows->currentRow()); });
    connect(l_pSave, &QPushButton::clicked, this, [this] { f_Save(); });
    connect(l_pTry, &QPushButton::clicked, this, &cSymbolEditor::f_Try);
    connect(l_pStop, &QPushButton::clicked, this, [this] { if (m_fnTry) m_fnTry({}, {}); });
}

}  // namespace bed
