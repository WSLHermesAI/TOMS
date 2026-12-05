#pragma once

#include <QWidget>

class cAtlasCanvas;
class cAtlasDocument;
class cCanvasView;
class QLabel;
class QStackedWidget;
class QTabBar;
class cSpriteEditCanvas;

// The central area: page tabs + the atlas canvas, or (in sprite edit mode) a breadcrumb bar +
// the sprite edit canvas.
class cCanvasPanel : public QWidget
{
    Q_OBJECT

public:
    explicit cCanvasPanel(cAtlasDocument* l_pDoc, QWidget* l_pParent = nullptr);

    cAtlasCanvas* f_AtlasCanvas() const { return m_pAtlas; }
    cSpriteEditCanvas* f_EditCanvas() const { return m_pEdit; }
    cCanvasView* f_CurrentView() const;
    bool f_IsEditMode() const;

public slots:
    void f_EnterEditMode(const QString& l_oSprite);
    void f_ExitEditMode();

signals:
    void f_EditModeChanged(bool l_bEditMode);
    void f_ZoomChanged(double l_dZoom);

private:
    void f_RefreshTabs();
    void f_RefreshBreadcrumb();

    cAtlasDocument* m_pDoc;
    QTabBar* m_pTabs;
    QWidget* m_pEditBar;
    QLabel* m_pBreadcrumb;
    QStackedWidget* m_pStack;
    cAtlasCanvas* m_pAtlas;
    cSpriteEditCanvas* m_pEdit;
};
