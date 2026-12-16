// aspect_box.h -- the game view at a chosen shape (landscape, portrait, a tall phone), centred in the space it has. The
// viewport is a fixed child (its native window never moves to another parent), only its size changes.
#pragma once
#include <QWidget>

namespace bed {

class cAspectBox : public QWidget {
public:
    explicit cAspectBox(QWidget* l_pParent = nullptr) : QWidget(l_pParent) {}
    void f_SetChild(QWidget* l_pW) { m_pChild = l_pW; l_pW->setParent(this); f_Place(); }
    void f_SetAspect(double l_dWOverH) { m_dAspect = l_dWOverH; f_Place(); }
protected:
    void resizeEvent(QResizeEvent*) override { f_Place(); }
private:
    void f_Place() {
        if (!m_pChild) return;
        if (m_dAspect <= 0.0) { m_pChild->setGeometry(rect()); return; }   // fill
        int l_iW = width(), l_iH = (int)(l_iW / m_dAspect);
        if (l_iH > height()) { l_iH = height(); l_iW = (int)(l_iH * m_dAspect); }
        m_pChild->setGeometry((width() - l_iW) / 2, (height() - l_iH) / 2, l_iW, l_iH);
    }
    QWidget* m_pChild = nullptr;
    double m_dAspect = 0.0;
};

}  // namespace bed
