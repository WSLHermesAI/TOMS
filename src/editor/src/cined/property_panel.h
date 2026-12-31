// property_panel.h -- the picked thing's own values as a form (docs/gameplay/48_CINEMATIC_STORY.md §6): a row for each field of its kind, choices from
// the names the scene and the game have, and below it the whole of it as text for what has no row. It tells what was changed; the
// window changes the scene.
#pragma once
#include "scene_doc.h"

#include <QWidget>

#include <functional>
#include <vector>

class QFormLayout;
class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace cined {

enum class eField { Text, LongText, Number, Whole, Flag, Pick, Names, Point, Pair, Color };

struct sField {
    const char* m_pszKey;            // "text.en": inside an object
    QString m_oLabel;
    eField m_eKind = eField::Text;
    QStringList m_vOptions;          // Pick: what is offered (anything may be typed)
    QString m_oTip;
};

class cPropertyPanel : public QWidget {
    Q_OBJECT
public:
    explicit cPropertyPanel(QWidget* l_pParent = nullptr);

    // key: what is shown, the same one again only takes the new values (the box being typed in keeps its cursor)
    void f_Show(const QString& l_oKey, const QString& l_oTitle, const ojson& l_jValue, const std::vector<sField>& l_vFields);
    void f_Clear() { f_Show(QString(), QString(), ojson(), {}); }
    QWidget* f_Box(const QString& l_oKey) const;      // a field's own box (the self-test)

    std::function<void(const std::string&, const ojson&)> m_fnSet;   // a field; null: taken away
    std::function<void(const ojson&)> m_fnWhole;                     // the text below, applied

private:
    void f_Build(const std::vector<sField>& l_vFields);
    void f_Fill();
    void f_Tell(const char* l_pszKey, const ojson& l_jV) { if (!m_bFilling && m_fnSet) m_fnSet(l_pszKey, l_jV); }

    QString m_oKey;
    ojson m_jValue;
    QStringList m_vShape;            // the rows there are: the same again needs no new boxes
    std::vector<std::function<void()>> m_vFill;
    bool m_bFilling = false;
    QLabel* m_pTitle = nullptr;
    QWidget* m_pForm = nullptr;
    QFormLayout* m_pRows = nullptr;
    QPlainTextEdit* m_pText = nullptr;
    QPushButton* m_pApply = nullptr;
};

// The rows of each kind of thing. people: the cast; spots: the cast and the marks; clips: what the picked person can play
struct sFieldNames { QStringList m_vPeople, m_vSpots, m_vClips, m_vSteps; };
std::vector<sField> f_CueFields(toms::eSceneTrack l_eTrack, const ojson& l_jCue, const sCatalog& l_oCat, const sFieldNames& l_oN);
std::vector<sField> f_StepFields(const ojson& l_jStep, const sFieldNames& l_oN);
std::vector<sField> f_PersonFields(const sCatalog& l_oCat, const sFieldNames& l_oN);
std::vector<sField> f_SceneFields(const sCatalog& l_oCat);

}  // namespace cined
