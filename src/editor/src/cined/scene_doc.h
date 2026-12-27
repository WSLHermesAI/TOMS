// scene_doc.h -- the Cinematic Editor's open scene (docs/gameplay/48_CINEMATIC_STORY.md §6): its JSON as it stands, every change undoable, read and
// written as assets/data/cinematics/<folder>/<id>.json. Saving writes the list of what the scene uses into it. No widgets.
#pragma once
#include "scene_book.h"

#include <QString>
#include <QStringList>
#include <QUndoStack>

#include <functional>
#include <map>
#include <string>

namespace cined {

using ojson = nlohmann::ordered_json;   // the file keeps the order of its keys

// The names a scene may use, read from the game's data, and who plays a scene
struct sCatalog {
    toms::sSceneCatalog m_oNames;
    std::map<std::string, std::string> m_mapEventOf;   // scene -> the event that plays it
    std::map<std::string, std::string> m_mapFloorOf;   // scene -> the floor with that event
    static sCatalog f_Read(const QString& l_oAssets);  // <repo>/assets
};

class cSceneDoc {
public:
    using tEdit = std::function<void(ojson&)>;

    explicit cSceneDoc(QString l_oFolder) : m_oFolder(std::move(l_oFolder)) {}   // assets/data/cinematics
    QStringList f_Scenes() const;                       // "ch01/c1_rescue_baker", ...
    bool f_Open(const QString& l_oName, QString& l_oError);
    bool f_New(const QString& l_oName, QString& l_oError);   // a small scene to begin with; not written yet
    bool f_Save(QString& l_oError);
    bool f_WriteTo(const QString& l_oPath, QString* l_pError) const;

    const QString& f_Name() const { return m_oName; }
    QString f_Path() const { return m_oName.isEmpty() ? QString() : m_oFolder + QStringLiteral("/") + m_oName + QStringLiteral(".json"); }
    const ojson& f_Json() const { return m_jScene; }
    nlohmann::json f_Plain() const { return nlohmann::json::parse(m_jScene.dump(), nullptr, false); }
    bool f_Dirty() const { return m_bNew || !m_oUndo.isClean(); }

    // A change: undone as one step. The same tag again (typing in one box, one drag) goes on with that step; "" never does.
    void f_Edit(const QString& l_oLabel, const QString& l_oTag, const tEdit& l_fnEdit);
    QUndoStack& f_Undo() { return m_oUndo; }
    void f_Set(const ojson& l_jScene) { m_jScene = l_jScene; if (m_fnChanged) m_fnChanged(); }   // (the undo steps')
    std::function<void()> m_fnChanged;

    static std::string f_Text(const ojson& l_jScene);   // as the file is written: one cue a line

private:
    QString m_oFolder, m_oName;
    ojson m_jScene;
    QUndoStack m_oUndo;
    bool m_bNew = false;
};

}  // namespace cined
