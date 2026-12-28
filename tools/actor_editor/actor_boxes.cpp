// actor_boxes.cpp -- see actor_boxes.h.
#include "actor_boxes.h"

#include <QCompleter>
#include <QLineEdit>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QWheelEvent>

#include <cmath>

namespace toms::next {

cNumberBox::cNumberBox(double l_dMin, double l_dMax, double l_dStep, int l_iDecimals, const QString& l_oSuffix) {
    setDecimals(l_iDecimals);
    setRange(l_dMin, l_dMax);
    setSingleStep(l_dStep);
    setSuffix(l_oSuffix);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumWidth(56);
    connect(this, &QDoubleSpinBox::valueChanged, this, [this](double l_dV) { if (m_fnSet) m_fnSet(l_dV); });
}

void cNumberBox::f_Fill(double l_dV) {
    if (std::abs(value() - l_dV) < 0.5 * std::pow(10.0, -decimals())) return;
    const QSignalBlocker l_oStill(this);
    setValue(l_dV);
}

void cNumberBox::wheelEvent(QWheelEvent* l_pE) { if (hasFocus()) QDoubleSpinBox::wheelEvent(l_pE); else l_pE->ignore(); }

cDragLabel::cDragLabel(const QString& l_oText, cNumberBox* l_pBox) : QLabel(l_oText), m_pBox(l_pBox) { setCursor(Qt::SizeHorCursor); setBuddy(l_pBox); }
void cDragLabel::mousePressEvent(QMouseEvent* l_pE) { m_iX = l_pE->globalPosition().toPoint().x(); m_dFrom = m_pBox->value(); }
void cDragLabel::mouseMoveEvent(QMouseEvent* l_pE) { if (l_pE->buttons() & Qt::LeftButton) m_pBox->setValue(m_dFrom + (l_pE->globalPosition().toPoint().x() - m_iX) * m_pBox->singleStep()); }

cNameBox::cNameBox(QWidget* l_pParent) : QComboBox(l_pParent) {
    setEditable(true);
    setInsertPolicy(QComboBox::NoInsert);
    setFocusPolicy(Qt::StrongFocus);
    setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    setMinimumContentsLength(12);
    completer()->setCompletionMode(QCompleter::PopupCompletion);
    completer()->setFilterMode(Qt::MatchContains);
    completer()->setCaseSensitivity(Qt::CaseInsensitive);
    connect(this, &QComboBox::activated, this, [this](int l_iAt) { f_Take(l_iAt); });
    connect(lineEdit(), &QLineEdit::editingFinished, this, [this] { f_Take(findText(currentText(), Qt::MatchFixedString)); });   // (no such name: the old one again)
}

void cNameBox::f_Fill(const QStringList& l_vNames, const QString& l_oEmpty, const QString& l_oValue) {
    const QSignalBlocker l_oStill(this);
    QStringList l_vShow = l_vNames;
    if (!l_oValue.isEmpty() && !l_vNames.contains(l_oValue)) l_vShow.prepend(l_oValue);   // what the file says, also when nothing has that name
    const QString l_oKey = l_oEmpty.isNull() ? QString() : l_oEmpty;
    if (m_vShown != QStringList{l_oKey} + l_vShow) {
        m_vShown = QStringList{l_oKey} + l_vShow;
        clear();
        if (!l_oKey.isEmpty()) addItem(l_oKey, QString());
        for (const QString& l_oN : l_vShow) addItem(l_oN, l_oN);
        m_oValue = QString();
        setCurrentIndex(-1);
    }
    if (currentIndex() >= 0 && m_oValue == l_oValue) return;
    m_oValue = l_oValue;
    setCurrentIndex(l_oValue.isEmpty() ? (l_oKey.isEmpty() ? -1 : 0) : findData(l_oValue));
    lineEdit()->setCursorPosition(0);   // a long name: its beginning
}

void cNameBox::f_Take(int l_iAt) {
    const QString l_oTo = l_iAt < 0 ? m_oValue : itemData(l_iAt).toString();
    if (l_iAt < 0 || l_oTo == m_oValue) { const QSignalBlocker l_oStill(this); setCurrentIndex(m_oValue.isEmpty() ? findData(QString()) : findData(m_oValue)); return; }
    m_oValue = l_oTo;
    if (m_fnSet) m_fnSet(l_oTo);
}

void cNameBox::wheelEvent(QWheelEvent* l_pE) { if (hasFocus()) QComboBox::wheelEvent(l_pE); else l_pE->ignore(); }

}  // namespace toms::next
