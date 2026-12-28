// actor_boxes.h -- the actor editor's small input widgets: a number (typed, or its name dragged left and right), and a name out of a
// long list, found by typing a part of it. The wheel changes neither unless it was clicked first, so a form scrolls safely.
#pragma once
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>

#include <functional>

namespace toms::next {

class cNumberBox : public QDoubleSpinBox {
public:
    cNumberBox(double l_dMin, double l_dMax, double l_dStep, int l_iDecimals, const QString& l_oSuffix);
    void f_Fill(double l_dV);                                      // shown, not told; the box being typed in keeps its cursor
    std::function<void(double)> m_fnSet;
protected:
    void wheelEvent(QWheelEvent* l_pE) override;
};

// A number's name: dragged, it changes the number
class cDragLabel : public QLabel {
public:
    cDragLabel(const QString& l_oText, cNumberBox* l_pBox);
protected:
    void mousePressEvent(QMouseEvent* l_pE) override;
    void mouseMoveEvent(QMouseEvent* l_pE) override;
private:
    cNumberBox* m_pBox;
    double m_dFrom = 0.0;
    int m_iX = 0;
};

class cNameBox : public QComboBox {
public:
    explicit cNameBox(QWidget* l_pParent = nullptr);
    // empty: the words for "no name"; null: there must be one
    void f_Fill(const QStringList& l_vNames, const QString& l_oEmpty, const QString& l_oValue);
    std::function<void(const QString&)> m_fnSet;
protected:
    void wheelEvent(QWheelEvent* l_pE) override;
private:
    void f_Take(int l_iAt);
    QStringList m_vShown;
    QString m_oValue;
};

}  // namespace toms::next
