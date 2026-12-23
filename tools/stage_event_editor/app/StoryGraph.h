// StoryGraph.h -- the "Story flow" tab: the whole story of the selected event, left to right as the player climbs
// (stage::cStoryFlow). Click an event anywhere: its story shows; click a node: that event's form.
//
//   gold line    one event leads to the other (a flag, a variable, "then fire"), with the value's name
//   grey line    the next floor of the same story
//   lower rows   events of other stories that lead here or follow from here; double-click: their own story
//   drag: pan    wheel: zoom    F: the whole story
#pragma once

#include "story_flow.h"

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QWidget>

#include <functional>
#include <string>

class QImage;
class QPainter;

struct sStoryGraphState {   // kept by the editor: the widget is made anew after every edit
    std::string m_strStory;           // "" = only the selected event and its neighbours
    std::string m_strShown;           // the selection when it was last drawn
    QPointF m_oPan{24, 24};
    double m_dZoom = 1.0;
    bool m_bPlaced = false;           // pan and zoom are set for this story
};

class cStoryGraph : public QWidget {
    Q_OBJECT
public:
    struct sLook { QString m_oTitle, m_oSub; QColor m_oColor; };   // how an event is shown
    struct sData {
        const stage::cStoryFlow* m_pFlow = nullptr;    // built for the story; read while the widget is made, then copied
        std::string m_strSelected;
        std::function<sLook(const std::string&)> m_fnLook;
        std::function<void(const std::string&)> m_fnOnSelect, m_fnOnOpenStory;
    };
    cStoryGraph(const sData& l_oData, sStoryGraphState& l_oSt, QWidget* l_pParent = nullptr);

    void f_Fit();
    QImage f_Picture() const;       // the whole story at full size (the screenshots)
    int f_NodeCount() const { return (int)m_vBoxes.size(); }

    QSize sizeHint() const override { return {800, 380}; }
    QSize minimumSizeHint() const override { return {200, 100}; }

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    struct sBox { std::string m_strId; bool m_bMember = true; QRectF m_oRect; sLook m_oLook; };
    const sBox* f_Box(const std::string& l_strId) const;
    const sBox* f_BoxAt(const QPointF& l_oWidget) const;
    void f_ShowSelected();          // brings it into view
    void f_DrawLinks(QPainter& l_oG) const;
    void f_DrawBoxes(QPainter& l_oG) const;

    std::string m_strSelected;
    std::vector<sBox> m_vBoxes;
    std::vector<stage::sFlowLink> m_vLinks;
    std::function<void(const std::string&)> m_fnOnSelect, m_fnOnOpenStory;
    sStoryGraphState& m_oSt;
    QPoint m_oPress;
    QPointF m_oPanStart;
    bool m_bPressed = false, m_bMoved = false;
};
