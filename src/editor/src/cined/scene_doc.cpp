// scene_doc.cpp -- see scene_doc.h.
#include "scene_doc.h"

#include "cinema_names.h"
#include "field_keys.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUndoCommand>

namespace cined {
namespace {

using namespace toms;

constexpr size_t g_nLineLong = 200;   // a value this short stays on one line

nlohmann::json f_Load(const QString& l_oPath) {
    QFile l_oF(l_oPath);
    return l_oF.open(QIODevice::ReadOnly) ? nlohmann::json::parse(l_oF.readAll().toStdString(), nullptr, false) : nlohmann::json();
}

std::string f_OneLine(const ojson& l_jV) {
    if (l_jV.is_object()) {
        std::string l_strO;
        for (auto l_oIt = l_jV.begin(); l_oIt != l_jV.end(); ++l_oIt) l_strO += (l_strO.empty() ? "" : ", ") + ojson(l_oIt.key()).dump() + ": " + f_OneLine(l_oIt.value());
        return "{" + l_strO + "}";
    }
    if (l_jV.is_array()) {
        std::string l_strO;
        for (const auto& l_jE : l_jV) l_strO += (l_strO.empty() ? "" : ", ") + f_OneLine(l_jE);
        return "[" + l_strO + "]";
    }
    return l_jV.dump();
}

void f_Put(std::string& l_strOut, const ojson& l_jV, int l_iDeep, bool l_bOpen) {   // open: never on one line
    const std::string l_strLine = f_OneLine(l_jV);
    if (!l_jV.is_structured() || l_jV.empty() || (!l_bOpen && l_strLine.size() <= g_nLineLong)) { l_strOut += l_strLine; return; }
    const std::string l_strIn((size_t)l_iDeep + 1, ' ');
    const bool l_bObject = l_jV.is_object();
    l_strOut += l_bObject ? "{" : "[";
    bool l_bFirst = true;
    for (auto l_oIt = l_jV.begin(); l_oIt != l_jV.end(); ++l_oIt) {
        l_strOut += (l_bFirst ? "\n" : ",\n") + l_strIn;
        l_bFirst = false;
        if (l_bObject) l_strOut += ojson(l_oIt.key()).dump() + ": ";
        const bool l_bSteps = l_bObject && (l_oIt.key() == field::g_pszSteps || l_oIt.key() == field::g_pszCast);
        const bool l_bStep = !l_bObject && l_iDeep == 1 && l_oIt.value().is_object() && l_oIt.value().contains(field::g_pszEnd);
        f_Put(l_strOut, l_oIt.value(), l_iDeep + 1, l_bSteps || l_bStep);
    }
    l_strOut += "\n" + std::string((size_t)l_iDeep, ' ') + (l_bObject ? "}" : "]");
}

class cEditStep : public QUndoCommand {
public:
    cEditStep(cSceneDoc& l_oDoc, const QString& l_oLabel, QString l_oTag, ojson l_jWas, ojson l_jIs)
        : QUndoCommand(l_oLabel), m_oDoc(l_oDoc), m_oTag(std::move(l_oTag)), m_jWas(std::move(l_jWas)), m_jIs(std::move(l_jIs)) {}
    void undo() override { m_oDoc.f_Set(m_jWas); }
    void redo() override { m_oDoc.f_Set(m_jIs); }
    int id() const override { return m_oTag.isEmpty() ? -1 : 1; }
    bool mergeWith(const QUndoCommand* l_pNext) override {
        const auto* l_pN = static_cast<const cEditStep*>(l_pNext);
        if (l_pN->m_oTag != m_oTag) return false;
        m_jIs = l_pN->m_jIs;
        return true;
    }
private:
    cSceneDoc& m_oDoc;
    QString m_oTag;
    ojson m_jWas, m_jIs;
};

void f_KeysOf(const nlohmann::json& l_jIn, std::set<std::string>& l_setTo) {
    if (l_jIn.is_object()) for (auto l_oIt = l_jIn.begin(); l_oIt != l_jIn.end(); ++l_oIt) l_setTo.insert(l_oIt.key());
}

nlohmann::json f_Part(const nlohmann::json& l_jIn, const char* l_pszKey) { return l_jIn.is_object() && l_jIn.contains(l_pszKey) ? l_jIn[l_pszKey] : nlohmann::json(); }

}  // namespace

sCatalog sCatalog::f_Read(const QString& l_oAssets) {
    sCatalog l_oC;
    const QString l_oData = l_oAssets + QStringLiteral("/data/");
    f_KeysOf(f_Part(f_Load(l_oData + QStringLiteral("actors3d.json")), field::g_pszActors), l_oC.m_oNames.m_setActors);
    f_KeysOf(f_Load(l_oData + QStringLiteral("enemies.json")), l_oC.m_oNames.m_setMonsters);
    std::set<std::string> l_setFiles;
    f_KeysOf(f_Part(f_Load(l_oAssets + QStringLiteral("/media/resources.json")), "resources"), l_setFiles);
    for (const std::string& l_strK : l_setFiles) if (l_strK.rfind("sfx.", 0) == 0 || l_strK.rfind("music.", 0) == 0) l_oC.m_oNames.m_setSounds.insert(l_strK);
    const nlohmann::json l_jFx = f_Part(f_Load(l_oAssets + QStringLiteral("/media/fx/battle.particle")), field::g_pszEffects), l_jPlaces = f_Part(f_Load(l_oData + QStringLiteral("battle.json")), "stages3d");
    for (const auto& l_jE : l_jFx) l_oC.m_oNames.m_setEffects.insert(l_jE.value(field::g_pszName, ""));
    for (const auto& l_jP : l_jPlaces) if (l_jP.is_object() && l_jP.contains(field::g_pszId)) l_oC.m_oNames.m_setPlaces.insert(l_jP[field::g_pszId].get<std::string>());
    std::map<std::string, std::string> l_mapSceneOf;   // by its event
    for (QDirIterator l_oIt(l_oData + QStringLiteral("events"), {QStringLiteral("*.json")}, QDir::Files, QDirIterator::Subdirectories); l_oIt.hasNext();) {
        const nlohmann::json l_jE = f_Load(l_oIt.next()), l_jActions = f_Part(l_jE, field::g_pszActions);
        for (const auto& l_jA : l_jActions)
            if (l_jA.is_object() && l_jA.value(field::g_pszType, "") == story_action::g_pszCinematic) l_mapSceneOf[l_jE.value("eventId", "")] = l_jA.value(field::g_pszScene, "");
    }
    for (const auto& [l_strEvent, l_strScene] : l_mapSceneOf) l_oC.m_mapEventOf[l_strScene] = l_strEvent;
    if (!l_mapSceneOf.empty())
        for (QDirIterator l_oIt(l_oData + QStringLiteral("story/floors"), {QStringLiteral("*.stage.json")}, QDir::Files); l_oIt.hasNext();) {
            QFile l_oF(l_oIt.next());
            if (!l_oF.open(QIODevice::ReadOnly)) continue;
            const QByteArray l_oText = l_oF.readAll();
            for (const auto& [l_strEvent, l_strScene] : l_mapSceneOf)
                if (l_oText.contains(QByteArray::fromStdString(l_strEvent + "\""))) l_oC.m_mapFloorOf[l_strScene] = QFileInfo(l_oF).fileName().section(QLatin1Char('.'), 0, 0).toStdString();
        }
    return l_oC;
}

std::string cSceneDoc::f_Text(const ojson& l_jScene) {
    std::string l_strOut;
    f_Put(l_strOut, l_jScene, 0, true);
    return l_strOut + "\n";
}

QStringList cSceneDoc::f_Scenes() const {
    QStringList l_vOut;
    const QDir l_oDir(m_oFolder);
    for (QDirIterator l_oIt(m_oFolder, {QStringLiteral("*.json")}, QDir::Files, QDirIterator::Subdirectories); l_oIt.hasNext();) {
        QString l_oS = l_oDir.relativeFilePath(l_oIt.next());
        l_oS.chop(5);
        l_vOut << l_oS;
    }
    l_vOut.sort();
    return l_vOut;
}

bool cSceneDoc::f_Open(const QString& l_oName, QString& l_oError) {
    QFile l_oF(m_oFolder + QStringLiteral("/") + l_oName + QStringLiteral(".json"));
    if (!l_oF.open(QIODevice::ReadOnly)) { l_oError = l_oF.errorString(); return false; }
    const ojson l_jS = ojson::parse(l_oF.readAll().toStdString(), nullptr, false);
    if (!l_jS.is_object()) { l_oError = QStringLiteral("JSON?"); return false; }
    m_oName = l_oName;
    m_bNew = false;
    m_oUndo.clear();
    f_Set(l_jS);
    return true;
}

bool cSceneDoc::f_New(const QString& l_oName, QString& l_oError) {
    static const QRegularExpression l_oGood(QStringLiteral("^[a-z0-9_]+/[a-z0-9_]+$"));
    if (!l_oGood.match(l_oName).hasMatch()) { l_oError = QStringLiteral("ch01/c1_my_scene"); return false; }
    if (QFile::exists(m_oFolder + QStringLiteral("/") + l_oName + QStringLiteral(".json"))) { l_oError = l_oName; return false; }
    const std::string l_strId = l_oName.section(QLatin1Char('/'), 1).toStdString();
    m_oName = l_oName;
    m_bNew = true;
    m_oUndo.clear();
    f_Set(ojson{{"id", l_strId}, {"title", {{"zh_TW", l_strId}, {"en", l_strId}}}, {"place", "village"},
        {"cast", {{"leo", {{"actor", "@hero"}, {"at", "left"}, {"face", "other"}, {"height", 1.7}, {"name", {{"zh_TW", "里歐"}, {"en", "Leo"}}}, {"color", "#9fd4ff"}}},
                  {"other", {{"actor", "folk_baker"}, {"at", "right"}, {"face", "leo"}, {"height", 1.65}, {"name", "npc.baker.name"}, {"color", "#ffd98a"}}}}},
        {"marks", {{"left", {-1.0, 0, -1.5}}, {"right", {1.0, 0, -1.8}}}},
        {"steps", ojson::array({{{"id", "start"}, {"end", "press"}, {"camera", ojson::array({{{"at", 0}, {"shot", "wide"}, {"of", ojson::array({"leo", "other"})}, {"cut", true}}})},
                                 {"words", ojson::array({{{"at", 500}, {"who", "other"}, {"text", {{"zh_TW", "……"}, {"en", "..."}}}}})}}})}});
    return true;
}

bool cSceneDoc::f_WriteTo(const QString& l_oPath, QString* l_pError) const {
    QDir().mkpath(QFileInfo(l_oPath).path());
    QSaveFile l_oF(l_oPath);
    const QByteArray l_oText = QByteArray::fromStdString(f_Text(m_jScene));
    if (l_oF.open(QIODevice::WriteOnly) && l_oF.write(l_oText) == l_oText.size() && l_oF.commit()) return true;
    if (l_pError) *l_pError = l_oF.errorString();
    return false;
}

bool cSceneDoc::f_Save(QString& l_oError) {
    if (m_oName.isEmpty()) return false;
    ojson l_jUses = ojson::parse(cSceneBook::f_Uses(f_Plain()).dump());
    if (!m_jScene.contains(field::g_pszUses) || m_jScene[field::g_pszUses] != l_jUses) m_jScene[field::g_pszUses] = std::move(l_jUses);   // (no undo step: it follows from the rest)
    if (!f_WriteTo(f_Path(), &l_oError)) return false;
    m_bNew = false;
    m_oUndo.setClean();
    if (m_fnChanged) m_fnChanged();
    return true;
}

void cSceneDoc::f_Edit(const QString& l_oLabel, const QString& l_oTag, const tEdit& l_fnEdit) {
    ojson l_jIs = m_jScene;
    l_fnEdit(l_jIs);
    if (l_jIs == m_jScene) return;
    m_oUndo.push(new cEditStep(*this, l_oLabel, l_oTag, m_jScene, l_jIs));
}

}  // namespace cined
