// cursor_hint.h -- the UI editor's hint: what the text cursor is on (an .rml element, an .rcss rule) glows in the game, a
// pulsing gold frame over each element it is (a document of our own over the game's). The window tells it where the cursor
// is (f_SetCursor); a timer places the frames again while there is something to show, as things move.
#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <functional>
#include <vector>

namespace Rml { class Context; class Element; class ElementDocument; }

class cBgfxViewport;

class cUiHint : public QObject {
public:
    cUiHint(cBgfxViewport* l_pView, QObject* l_pParent);
    std::function<void(const QString&, int)> m_fnSay;   // the status line: a text and how long (ms)

    void f_SetOn() { m_bOn = true; }
    void f_SetOff();
    void f_SetCursor(const QString& l_oFile, const QString& l_oT, int l_iPos);   // the open file, its text, the cursor's place in it
    void f_Drop();                                        // closes it (before a reload; a new context)
    void f_Update();                                      // places the frames now
    QStringList f_Selectors() const { return m_oSelectors; }
    int f_Count() const { return m_iCount; }              // how many elements on screen glow
    bool f_IsOurs(const Rml::ElementDocument* l_pDoc) const { return l_pDoc == m_pDoc; }   // the hint's document, not a screen of the game

private:
    std::vector<Rml::Element*> f_Find(Rml::Context* l_pCtx) const;
    cBgfxViewport* m_pView = nullptr;
    QStringList m_oSelectors;
    QString m_oFile;                                      // an .rml hint looks only in documents loaded from this file
    bool m_bOn = true;
    int m_iCount = 0;
    Rml::ElementDocument* m_pDoc = nullptr;
    Rml::Context* m_pCtx = nullptr;
    QTimer m_oTimer;
};
