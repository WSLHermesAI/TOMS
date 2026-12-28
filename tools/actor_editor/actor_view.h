// actor_view.h -- the fighters' picture in the window: a widget bgfx renders into (as src/editor/src/bgfx_viewport.h does for the game),
// drawing cActorEditor's scene and turning its camera with the mouse. The marks of the places are drawn by Qt on a see-through
// window over it: Qt cannot paint into a picture bgfx owns.
#pragma once
#include <QColor>
#include <QElapsedTimer>
#include <QPoint>
#include <QString>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <vector>

namespace toms::next {
class cActorEditor;

// A place shown in the picture
struct sPlaceMark { QPointF m_oAt; QString m_oText; QColor m_oColor; double m_dRadius = 3.0; };

class cPlaceMarks : public QWidget {
public:
    explicit cPlaceMarks(QWidget* l_pOver);
    void f_Show(std::vector<sPlaceMark> l_vMarks, bool l_bOnScreen);   // none: hidden. Not on the screen: only kept, for a picture
    void f_Paint(QPainter& l_oP) const;
protected:
    void paintEvent(QPaintEvent* l_pE) override;
private:
    QWidget* m_pOver;
    std::vector<sPlaceMark> m_vMarks;
};

class cActorView : public QWidget {
public:
    explicit cActorView(cActorEditor& l_oEditor, QWidget* l_pParent = nullptr);
    ~cActorView() override;
    QPaintEngine* paintEngine() const override { return nullptr; }

    // bgfx and the scene, once the window is made. hidden: frames only by f_Frame, no sound, files waited for
    bool f_Start(const std::string& l_strAssetDir, const std::string& l_strRenderer, bool l_bHidden, std::string& l_strError);
    void f_Frame(float l_fMs);                                     // one picture
    void f_SavePicture(const QString& l_oFile);                    // of the next frame
    static int f_PicturesWritten();
    void f_PaintMarks(QPainter& l_oP) const { m_pMarks->f_Paint(l_oP); }

    std::function<std::vector<sPlaceMark>()> m_fnMarks;            // asked for after each picture
    std::function<void()> m_fnFrame;                               // a picture was drawn: the time line follows

protected:
    void resizeEvent(QResizeEvent* l_pE) override;
    void paintEvent(QPaintEvent*) override {}
    void mousePressEvent(QMouseEvent* l_pE) override;
    void mouseMoveEvent(QMouseEvent* l_pE) override;
    void wheelEvent(QWheelEvent* l_pE) override;

private:
    uint32_t f_PixelW() const;
    uint32_t f_PixelH() const;
    cActorEditor& m_oEd;
    cPlaceMarks* m_pMarks;
    QTimer m_oTimer;
    QElapsedTimer m_oClock;
    QPointF m_oLast;
    bool m_bBgfx = false, m_bScene = false, m_bHidden = false;
};

}  // namespace toms::next
