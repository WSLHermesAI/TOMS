// camera_hand.h -- the Cinematic Editor's hand on the camera: while it is on, the mouse over the game's picture turns the view round the point
// looked at (left button), moves it (right or middle button) and brings it nearer (wheel); the game sees no mouse.
#pragma once
#include "scene_camera.h"   // sSceneView

#include <QObject>
#include <QPointF>

#include <functional>

namespace cined {

class cCameraHand : public QObject {
    Q_OBJECT
public:
    using tView = toms::sSceneView;
    cCameraHand(QWidget* l_pOver, std::function<void(const tView*)> l_fnShow);   // null: the scene's own camera again
    void f_Hold(bool l_bOn, const tView& l_oFrom);
    bool f_On() const { return m_bOn; }
    const tView& f_View() const { return m_oView; }
    void f_Turn(float l_fX, float l_fY);     // degrees
    void f_Move(float l_fX, float l_fY);     // shares of the picture's height
    void f_Near(float l_fSteps);

protected:
    bool eventFilter(QObject* l_pO, QEvent* l_pE) override;

private:
    QWidget* m_pOver;
    std::function<void(const tView*)> m_fnShow;
    tView m_oView;
    QPointF m_oWas;
    bool m_bOn = false;
};

}  // namespace cined
