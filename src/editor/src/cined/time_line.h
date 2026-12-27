// time_line.h -- a step's time line (docs/gameplay/48_CINEMATIC_STORY.md §6.3): six tracks (camera, people, words, effects, sounds, story), a block
// for each cue at its moment and as long as it takes, the play head. Drawn by hand; it changes nothing itself: a click, a drag and a seek are told by the callbacks.
#pragma once
#include "scene_doc.h"

#include <QWidget>

#include <functional>
#include <vector>

namespace cined {

class cTimeLine : public QWidget {
    Q_OBJECT
public:
    explicit cTimeLine(QWidget* l_pParent = nullptr);

    void f_SetStep(const ojson& l_jStep);
    void f_SetHead(int l_iMs);
    void f_SetPicked(int l_iTrack, int l_iCue);          // -1: none
    int f_Head() const { return m_iHead; }
    int f_LengthMs() const { return m_iLength; }
    int f_BlockCount() const { return (int)m_vBlocks.size(); }
    QRect f_BlockRect(int l_iTrack, int l_iCue) const;   // (the self-test clicks there)
    int f_XOf(int l_iMs) const;

    std::function<void(int, int)> m_fnPicked;            // track, which of it
    std::function<void(int, int, int)> m_fnMoved;        // ... to this moment
    std::function<void(int, int, int)> m_fnLength;       // ... so long
    std::function<void(int)> m_fnSeek;

    QSize sizeHint() const override { return {700, 216}; }
    QSize minimumSizeHint() const override { return {320, 216}; }

protected:
    void paintEvent(QPaintEvent* l_pE) override;
    void mousePressEvent(QMouseEvent* l_pE) override;
    void mouseMoveEvent(QMouseEvent* l_pE) override;
    void mouseReleaseEvent(QMouseEvent* l_pE) override;

private:
    struct sBlock { int m_iTrack, m_iCue, m_iAt, m_iMs, m_iRow; QString m_oText; };
    int f_MsAt(int l_iX) const;
    static QString f_Said(toms::eSceneTrack l_eTrack, const ojson& l_jCue);
    QRect f_RectOf(const sBlock& l_oB) const;

    std::vector<sBlock> m_vBlocks;
    std::vector<int> m_vTop, m_vRows;      // each track's first row on the screen, how many rows it has
    int m_iLength = 0, m_iHead = 0, m_iTrack = -1, m_iCue = -1;
    enum class eDrag { None, Move, Length, Seek };
    eDrag m_eDrag = eDrag::None;
    int m_iGrabMs = 0, m_iGrabX = 0;
    sBlock m_oGrab{};
};

}  // namespace cined
