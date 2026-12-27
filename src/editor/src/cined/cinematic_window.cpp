// cinematic_window.cpp -- see cinematic_window.h: what is picked and changed, and the game's picture of it. The widgets are made in
// cinematic_window_build.cpp.
#include "cinematic_window.h"

#include "camera_hand.h"
#include "property_panel.h"
#include "time_line.h"

#include "actor3d.h"
#include "bgfx_viewport.h"
#include "cinema_names.h"
#include "cinema_system.h"
#include "field_keys.h"
#include "game.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTreeWidget>

namespace cined {
namespace {

using namespace toms;

constexpr eSceneTrack g_arrTracks[] = {eSceneTrack::Camera, eSceneTrack::Actor, eSceneTrack::Words, eSceneTrack::Effect, eSceneTrack::Sound, eSceneTrack::Story};
const char* f_TrackKey(int l_iTrack) { return cSceneBook::f_TrackField(g_arrTracks[l_iTrack]); }

QStringList f_KeysOf(const ojson& l_jIn, const char* l_pszKey) {
    QStringList l_vOut;
    if (l_jIn.is_object() && l_jIn.contains(l_pszKey) && l_jIn[l_pszKey].is_object()) for (auto l_oIt = l_jIn[l_pszKey].begin(); l_oIt != l_jIn[l_pszKey].end(); ++l_oIt) l_vOut << QString::fromStdString(l_oIt.key());
    return l_vOut;
}

int f_StepCount(const ojson& l_jScene) { return l_jScene.is_object() && l_jScene.contains(field::g_pszSteps) ? (int)l_jScene[field::g_pszSteps].size() : 0; }

}  // namespace

void cCinematicWindow::f_Say(const QString& l_oText) { statusBar()->showMessage(l_oText, 6000); }
void cCinematicWindow::f_Warn(const QString& l_oText) {
    if (m_bQuiet) std::fprintf(stderr, "[cinematic_editor] %s\n", l_oText.toStdString().c_str());
    else QMessageBox::warning(this, windowTitle(), l_oText);
}

toms::cCinemaSystem* cCinematicWindow::f_Cinema() const {
    cGame* l_pG = m_pView->f_Session().f_Running() ? m_pView->f_Session().f_Game() : nullptr;
    return l_pG ? &l_pG->f_Cinema() : nullptr;
}

// ---- the file ----

bool cCinematicWindow::f_LetGo() {
    if (!m_upDoc->f_Dirty() || m_bQuiet) return true;
    const auto l_eHow = QMessageBox::question(this, windowTitle(), tr("Save the changes to %1?").arg(m_upDoc->f_Name()), QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    return l_eHow == QMessageBox::Discard || (l_eHow == QMessageBox::Save && f_Save());
}

bool cCinematicWindow::f_Open(const QString& l_oName) {
    f_Play(false);
    m_oPick = sPick{};
    m_oPick.m_eKind = sPick::eKind::Step;
    m_pLine->f_SetHead(0);
    QString l_oError;
    const bool l_bOk = m_upDoc->f_Open(l_oName, l_oError);
    if (!l_bOk) f_Warn(tr("%1 cannot be opened: %2").arg(l_oName, l_oError));
    const QSignalBlocker l_oStill(m_pScenes);
    if (m_pScenes->findText(m_upDoc->f_Name()) < 0) m_pScenes->addItem(m_upDoc->f_Name());
    m_pScenes->setCurrentText(m_upDoc->f_Name());
    f_StartGame();
    return l_bOk;
}

bool cCinematicWindow::f_New(const QString& l_oName) {
    QString l_oError;
    if (!m_upDoc->f_New(l_oName, l_oError)) { f_Warn(tr("A new scene needs a folder and a name nobody has yet, in small letters, such as ch01/c1_my_scene (%1).").arg(l_oError)); return false; }
    m_oPick = sPick{};
    m_oPick.m_eKind = sPick::eKind::Step;
    const QSignalBlocker l_oStill(m_pScenes);
    m_pScenes->addItem(l_oName);
    m_pScenes->setCurrentText(l_oName);
    f_StartGame();
    f_Changed();
    return true;
}

bool cCinematicWindow::f_Save() {
    QString l_oError;
    if (!m_upDoc->f_Save(l_oError)) { f_Warn(tr("%1 cannot be written: %2").arg(m_upDoc->f_Path(), l_oError)); return false; }
    f_Say(m_iMissing > 0 ? tr("Saved, but the scene uses something the game does not have (red on the right).") : tr("Saved: %1").arg(m_upDoc->f_Path()));
    return true;
}

void cCinematicWindow::closeEvent(QCloseEvent* l_pE) { if (f_LetGo()) l_pE->accept(); else l_pE->ignore(); }

// ---- what is picked ----

ojson* cCinematicWindow::f_PartOf(ojson& l_jScene, const sPick& l_oP) const {
    auto l_fnIn = [](ojson& l_jIn, const std::string& l_strKey) -> ojson* { return l_jIn.is_object() && l_jIn.contains(l_strKey) ? &l_jIn[l_strKey] : nullptr; };
    if (l_oP.m_eKind == sPick::eKind::Scene) return &l_jScene;
    if (l_oP.m_eKind == sPick::eKind::Person || l_oP.m_eKind == sPick::eKind::Mark) {
        ojson* l_pAll = l_fnIn(l_jScene, l_oP.m_eKind == sPick::eKind::Person ? field::g_pszCast : field::g_pszMarks);
        return l_pAll ? l_fnIn(*l_pAll, l_oP.m_strName) : nullptr;
    }
    ojson* l_pSteps = l_fnIn(l_jScene, field::g_pszSteps);
    if (!l_pSteps || l_oP.m_iStep < 0 || l_oP.m_iStep >= (int)l_pSteps->size()) return nullptr;
    ojson& l_jStep = (*l_pSteps)[(size_t)l_oP.m_iStep];
    if (l_oP.m_eKind == sPick::eKind::Step) return &l_jStep;
    ojson* l_pCues = l_fnIn(l_jStep, f_TrackKey(l_oP.m_iTrack));
    return l_pCues && l_oP.m_iCue < (int)l_pCues->size() ? &(*l_pCues)[(size_t)l_oP.m_iCue] : nullptr;
}

void cCinematicWindow::f_Pick(const sPick& l_oP) {
    const bool l_bOther = l_oP.m_iStep != m_oPick.m_iStep;
    m_oPick = l_oP;
    if (l_bOther) { f_Play(false); m_pLine->f_SetHead(0); }
    f_ShowTree();
    f_ShowPanel();
    if (l_bOther) f_ShowPicture();
}

void cCinematicWindow::f_Changed() {
    ojson l_jS = m_upDoc->f_Json();
    m_oPick.m_iStep = std::clamp(m_oPick.m_iStep, 0, std::max(0, f_StepCount(l_jS) - 1));
    if (!f_PartOf(l_jS, m_oPick)) m_oPick.m_eKind = f_StepCount(l_jS) > 0 ? sPick::eKind::Step : sPick::eKind::Scene;
    setWindowTitle(tr("TOMS Cinematic Editor") + QStringLiteral(" - ") + m_upDoc->f_Name() + (m_upDoc->f_Dirty() ? QStringLiteral(" *") : QString()));
    f_ShowTree();
    f_ShowPanel();
    f_ShowUses();
    f_ShowPicture();
}

void cCinematicWindow::f_ShowPanel() {
    ojson l_jS = m_upDoc->f_Json();
    const ojson* l_pPart = f_PartOf(l_jS, m_oPick);
    sPick l_oStep = m_oPick;
    l_oStep.m_eKind = sPick::eKind::Step;
    const ojson* l_pStep = f_PartOf(l_jS, l_oStep);
    m_pLine->f_SetStep(l_pStep ? *l_pStep : ojson::object());
    m_pLine->f_SetPicked(m_oPick.m_eKind == sPick::eKind::Cue ? m_oPick.m_iTrack : -1, m_oPick.m_iCue);
    if (!l_pPart) { m_pPanel->f_Clear(); return; }
    sFieldNames l_oN;
    l_oN.m_vPeople = f_KeysOf(l_jS, field::g_pszCast);
    l_oN.m_vSpots = l_oN.m_vPeople + f_KeysOf(l_jS, field::g_pszMarks);
    if (l_jS.contains(field::g_pszSteps)) for (const auto& l_jT : l_jS[field::g_pszSteps]) l_oN.m_vSteps << QString::fromStdString(l_jT.value(field::g_pszId, ""));
    const std::string l_strWho = m_oPick.m_eKind == sPick::eKind::Person ? m_oPick.m_strName : l_pPart->is_object() && l_pPart->contains(field::g_pszWho) && (*l_pPart)[field::g_pszWho].is_string() ? (*l_pPart)[field::g_pszWho].get<std::string>() : std::string();
    if (const cCinemaSystem* l_pC = f_Cinema())
        if (const sScenePerson* l_pP = l_pC->f_People().f_Find(l_strWho); l_pP && l_pP->m_upActor) for (const std::string& l_strC : l_pP->m_upActor->f_ClipNames()) l_oN.m_vClips << QString::fromStdString(l_strC);
    l_oN.m_vClips.sort();
    const QString l_oKey = QString::number((int)m_oPick.m_eKind) + QString::fromStdString(m_oPick.m_strName) + QStringLiteral("/%1/%2/%3").arg(m_oPick.m_iStep).arg(m_oPick.m_iTrack).arg(m_oPick.m_iCue);
    const QString l_oStepName = l_pStep ? QString::fromStdString(l_pStep->value(field::g_pszId, "")) : QString();
    switch (m_oPick.m_eKind) {
        case sPick::eKind::Scene: {   // (without its long lists: they have their own places)
            ojson l_jHead = *l_pPart;
            for (const char* l_pszK : {field::g_pszSteps, field::g_pszCast, field::g_pszMarks, field::g_pszUses}) l_jHead.erase(l_pszK);
            m_pPanel->f_Show(l_oKey, tr("The scene"), l_jHead, f_SceneFields(m_oCatalog));
            break;
        }
        case sPick::eKind::Person: m_pPanel->f_Show(l_oKey, tr("Person: %1").arg(QString::fromStdString(m_oPick.m_strName)), *l_pPart, f_PersonFields(m_oCatalog, l_oN)); break;
        case sPick::eKind::Mark: m_pPanel->f_Show(l_oKey, tr("Mark: %1 (right, up, toward the camera; metres)").arg(QString::fromStdString(m_oPick.m_strName)), ojson{{field::g_pszPlace, *l_pPart}}, {{field::g_pszPlace, tr("Place"), eField::Point}}); break;
        case sPick::eKind::Step: {    // (its cues are on the time line)
            ojson l_jHead = *l_pPart;
            for (int l_iT = 0; l_iT < 6; l_iT++) l_jHead.erase(f_TrackKey(l_iT));
            m_pPanel->f_Show(l_oKey, tr("Step: %1").arg(l_oStepName), l_jHead, f_StepFields(*l_pPart, l_oN));
            break;
        }
        case sPick::eKind::Cue: m_pPanel->f_Show(l_oKey, tr("Step %1: a cue").arg(l_oStepName), *l_pPart, f_CueFields(g_arrTracks[m_oPick.m_iTrack], *l_pPart, m_oCatalog, l_oN)); break;
    }
}

// ---- changes ----

void cCinematicWindow::f_SetField(const std::string& l_strKey, const ojson& l_jV) {
    const sPick l_oP = m_oPick;
    m_upDoc->f_Edit(tr("Change"), QString::fromStdString(l_strKey) + QStringLiteral("/%1/%2/%3/%4").arg((int)l_oP.m_eKind).arg(l_oP.m_iStep).arg(l_oP.m_iTrack).arg(l_oP.m_iCue) + QString::fromStdString(l_oP.m_strName), [&](ojson& l_jS) {
        ojson* l_pPart = f_PartOf(l_jS, l_oP);
        if (!l_pPart) return;
        if (l_oP.m_eKind == sPick::eKind::Mark) { if (l_jV.is_array()) *l_pPart = l_jV; return; }
        std::string l_strRest = l_strKey;
        ojson* l_pIn = l_pPart;
        for (size_t l_nDot; (l_nDot = l_strRest.find('.')) != std::string::npos; l_strRest = l_strRest.substr(l_nDot + 1)) {
            ojson& l_jNext = (*l_pIn)[l_strRest.substr(0, l_nDot)];
            if (!l_jNext.is_object()) l_jNext = ojson::object();
            l_pIn = &l_jNext;
        }
        if (l_jV.is_null()) l_pIn->erase(l_strRest);
        else (*l_pIn)[l_strRest] = l_jV;
        if (l_pIn != l_pPart && l_pIn->empty()) l_pPart->erase(l_strKey.substr(0, l_strKey.find('.')));
    });
}

void cCinematicWindow::f_SetWhole(const ojson& l_jV) {
    const sPick l_oP = m_oPick;
    m_upDoc->f_Edit(tr("Change as text"), QString(), [&](ojson& l_jS) {
        ojson* l_pPart = f_PartOf(l_jS, l_oP);
        if (!l_pPart || !l_jV.is_object()) return;
        if (l_oP.m_eKind == sPick::eKind::Mark) { if (l_jV.contains(field::g_pszPlace)) *l_pPart = l_jV[field::g_pszPlace]; return; }
        ojson l_jNew = l_jV;   // what the text did not show stays
        std::vector<const char*> l_vKept;
        if (l_oP.m_eKind == sPick::eKind::Scene) l_vKept = {field::g_pszCast, field::g_pszMarks, field::g_pszSteps, field::g_pszUses};
        if (l_oP.m_eKind == sPick::eKind::Step) for (int l_iT = 0; l_iT < 6; l_iT++) l_vKept.push_back(f_TrackKey(l_iT));
        for (const char* l_pszK : l_vKept) if (l_pPart->contains(l_pszK) && !l_jNew.contains(l_pszK)) l_jNew[l_pszK] = (*l_pPart)[l_pszK];
        *l_pPart = l_jNew;
    });
}

std::string cCinematicWindow::f_FreeName(const char* l_pszStart, const ojson& l_jIn) const {
    for (int l_iN = 1;; l_iN++) {
        const std::string l_strName = l_pszStart + std::to_string(l_iN);
        bool l_bUsed = l_jIn.is_object() && l_jIn.contains(l_strName);
        if (l_jIn.is_array()) for (const auto& l_jE : l_jIn) l_bUsed = l_bUsed || l_jE.value(field::g_pszId, "") == l_strName;
        if (!l_bUsed) return l_strName;
    }
}

void cCinematicWindow::f_AddCue(int l_iTrack) {
    const ojson& l_jS = m_upDoc->f_Json();
    if (f_StepCount(l_jS) == 0) return;
    const QStringList l_vPeople = f_KeysOf(l_jS, field::g_pszCast);
    const std::string l_strWho = l_vPeople.isEmpty() ? std::string() : l_vPeople.first().toStdString();
    ojson l_jCue{{field::g_pszAt, (m_pLine->f_Head() + 25) / 50 * 50}};
    switch (g_arrTracks[l_iTrack]) {
        case eSceneTrack::Camera: l_jCue[field::g_pszShot] = cinema_shot::g_pszWide; l_jCue[field::g_pszMs] = 1200; break;
        case eSceneTrack::Actor: l_jCue[field::g_pszWho] = l_strWho; l_jCue[field::g_pszDo] = cinema_do::g_pszClip; l_jCue[field::g_pszClip] = "talk"; break;
        case eSceneTrack::Words: l_jCue[field::g_pszWho] = l_strWho; l_jCue[field::g_pszText] = {{"zh_TW", "……"}, {"en", "..."}}; break;
        case eSceneTrack::Effect: l_jCue[field::g_pszFx] = "miss_puff"; l_jCue[field::g_pszOn] = l_strWho; break;
        case eSceneTrack::Sound: l_jCue[field::g_pszSound] = "sfx.walk"; break;
        default: l_jCue[field::g_pszType] = "setFlag"; break;
    }
    sPick l_oP = m_oPick;
    l_oP.m_eKind = sPick::eKind::Cue;
    l_oP.m_iTrack = l_iTrack;
    l_oP.m_iCue = (int)l_jS[field::g_pszSteps][(size_t)m_oPick.m_iStep].value(f_TrackKey(l_iTrack), ojson::array()).size();
    m_upDoc->f_Edit(tr("New cue"), QString(), [&](ojson& l_jIn) {
        ojson& l_jCues = l_jIn[field::g_pszSteps][(size_t)l_oP.m_iStep][f_TrackKey(l_iTrack)];
        if (!l_jCues.is_array()) l_jCues = ojson::array();
        l_jCues.push_back(l_jCue);
    });
    f_Pick(l_oP);
}

void cCinematicWindow::f_AddStep() {
    const int l_iAt = std::min(m_oPick.m_iStep + 1, f_StepCount(m_upDoc->f_Json()));
    m_upDoc->f_Edit(tr("New step"), QString(), [&](ojson& l_jS) {
        ojson& l_jAll = l_jS[field::g_pszSteps];
        if (!l_jAll.is_array()) l_jAll = ojson::array();
        l_jAll.insert(l_jAll.begin() + l_iAt, ojson{{field::g_pszId, f_FreeName("step", l_jAll)}, {field::g_pszEnd, cinema_end::g_pszPress}});
    });
    sPick l_oP;
    l_oP.m_eKind = sPick::eKind::Step;
    l_oP.m_iStep = l_iAt;
    f_Pick(l_oP);
}

void cCinematicWindow::f_AddPerson() {
    sPick l_oP = m_oPick;
    l_oP.m_eKind = sPick::eKind::Person;
    l_oP.m_strName = f_FreeName("person", m_upDoc->f_Json().value(field::g_pszCast, ojson::object()));
    const QStringList l_vMarks = f_KeysOf(m_upDoc->f_Json(), field::g_pszMarks);
    m_upDoc->f_Edit(tr("New person"), QString(), [&](ojson& l_jS) {
        l_jS[field::g_pszCast][l_oP.m_strName] = ojson{{field::g_pszActor, "folk_baker"}, {field::g_pszHeight, 1.65}};
        if (!l_vMarks.isEmpty()) l_jS[field::g_pszCast][l_oP.m_strName][field::g_pszAt] = l_vMarks.last().toStdString();
    });
    f_Pick(l_oP);
}

void cCinematicWindow::f_AddMark() {
    sPick l_oP = m_oPick;
    l_oP.m_eKind = sPick::eKind::Mark;
    l_oP.m_strName = f_FreeName("mark", m_upDoc->f_Json().value(field::g_pszMarks, ojson::object()));
    m_upDoc->f_Edit(tr("New mark"), QString(), [&](ojson& l_jS) { l_jS[field::g_pszMarks][l_oP.m_strName] = ojson::array({0.0, 0, -1.0}); });
    f_Pick(l_oP);
}

void cCinematicWindow::f_Duplicate() {
    sPick l_oP = m_oPick;
    if (l_oP.m_eKind != sPick::eKind::Cue && l_oP.m_eKind != sPick::eKind::Step) { f_Say(tr("Pick a step or a cue first.")); return; }
    ojson l_jWas = m_upDoc->f_Json();
    const ojson* l_pPart = f_PartOf(l_jWas, l_oP);
    if (!l_pPart) return;
    ojson l_jCopy = *l_pPart;
    m_upDoc->f_Edit(tr("Duplicate"), QString(), [&](ojson& l_jS) {
        ojson& l_jSteps = l_jS[field::g_pszSteps];
        if (l_oP.m_eKind == sPick::eKind::Step) {
            l_jCopy[field::g_pszId] = f_FreeName((l_jCopy.value(field::g_pszId, "step") + "_").c_str(), l_jSteps);
            l_jSteps.insert(l_jSteps.begin() + ++l_oP.m_iStep, l_jCopy);
        } else {
            ojson& l_jCues = l_jSteps[(size_t)l_oP.m_iStep][f_TrackKey(l_oP.m_iTrack)];
            l_jCopy[field::g_pszAt] = l_jCopy.value(field::g_pszAt, 0) + 500;
            l_oP.m_iCue = (int)l_jCues.size();
            l_jCues.push_back(l_jCopy);
        }
    });
    f_Pick(l_oP);
}

void cCinematicWindow::f_Delete() {
    const sPick l_oP = m_oPick;
    if (l_oP.m_eKind == sPick::eKind::Scene) return;
    m_upDoc->f_Edit(tr("Delete"), QString(), [&](ojson& l_jS) {
        if (!f_PartOf(l_jS, l_oP)) return;
        if (l_oP.m_eKind == sPick::eKind::Person) l_jS[field::g_pszCast].erase(l_oP.m_strName);
        else if (l_oP.m_eKind == sPick::eKind::Mark) l_jS[field::g_pszMarks].erase(l_oP.m_strName);
        else if (l_oP.m_eKind == sPick::eKind::Step) l_jS[field::g_pszSteps].erase((size_t)l_oP.m_iStep);
        else {
            ojson& l_jStep = l_jS[field::g_pszSteps][(size_t)l_oP.m_iStep];
            l_jStep[f_TrackKey(l_oP.m_iTrack)].erase((size_t)l_oP.m_iCue);
            if (l_jStep[f_TrackKey(l_oP.m_iTrack)].empty()) l_jStep.erase(f_TrackKey(l_oP.m_iTrack));
        }
    });
    if (l_oP.m_eKind == sPick::eKind::Cue) { m_oPick.m_eKind = sPick::eKind::Step; f_Changed(); }   // (not the cue that moved into its place)
}

void cCinematicWindow::f_MoveStep(int l_iBy) {
    const int l_iFrom = m_oPick.m_iStep, l_iTo = l_iFrom + l_iBy;
    if (l_iTo < 0 || l_iTo >= f_StepCount(m_upDoc->f_Json())) return;
    m_upDoc->f_Edit(tr("Move step"), QString(), [&](ojson& l_jS) { std::swap(l_jS[field::g_pszSteps][(size_t)l_iFrom], l_jS[field::g_pszSteps][(size_t)l_iTo]); });
    sPick l_oP;
    l_oP.m_eKind = sPick::eKind::Step;
    l_oP.m_iStep = l_iTo;
    f_Pick(l_oP);
}

void cCinematicWindow::f_TakeView() {
    const cCinemaSystem* l_pC = f_Cinema();
    if (!l_pC || !l_pC->f_On()) { f_Say(tr("The game's picture is not here yet.")); return; }
    const sSceneView l_oV = l_pC->f_ViewNow();
    const bool l_bNew = m_oPick.m_eKind != sPick::eKind::Cue || g_arrTracks[m_oPick.m_iTrack] != eSceneTrack::Camera;
    if (l_bNew) f_AddCue(0);
    const sPick l_oP = m_oPick;
    m_pHandButton->setChecked(false);
    auto l_fnThree = [](const glm::vec3& l_v3P) { ojson l_jO = ojson::array(); for (int l_iK = 0; l_iK < 3; l_iK++) l_jO.push_back(std::round(l_v3P[l_iK] * 100.0) / 100.0); return l_jO; };
    m_upDoc->f_Edit(tr("Take this view"), QString(), [&](ojson& l_jS) {
        ojson* l_pCue = f_PartOf(l_jS, l_oP);
        if (!l_pCue) return;
        for (const char* l_pszK : {field::g_pszDist, field::g_pszTurn, field::g_pszSide, field::g_pszHeight, field::g_pszOf}) l_pCue->erase(l_pszK);
        (*l_pCue)[field::g_pszShot] = cinema_shot::g_pszFree;
        if (l_bNew) { (*l_pCue)[field::g_pszCut] = true; l_pCue->erase(field::g_pszMs); }   // (seen at this very moment)
        (*l_pCue)["eye"] = l_fnThree(l_oV.m_v3Eye);
        (*l_pCue)["look"] = l_fnThree(l_oV.m_v3Look);
        (*l_pCue)["fov"] = std::round(l_oV.m_fFovY * 10.0) / 10.0;
    });
    ojson l_jS = m_upDoc->f_Json();
    const ojson* l_pCue = f_PartOf(l_jS, l_oP);
    if (!l_pCue) return;
    int l_iAt = l_pCue->value(field::g_pszAt, 0), l_iShow = l_iAt + (l_pCue->value(field::g_pszCut, false) ? 0 : l_pCue->value(field::g_pszMs, 1200));   // where the camera has arrived
    for (const auto& l_jC : l_jS[field::g_pszSteps][(size_t)l_oP.m_iStep][field::g_pszCamera]) if (const int l_iNext = l_jC.value(field::g_pszAt, 0); l_iNext > l_iAt) l_iShow = std::min(l_iShow, l_iNext - 1);
    f_SeekTo(l_iShow);
}

// ---- the game's picture ----

void cCinematicWindow::f_StartGame() {
    const auto l_itF = m_oCatalog.m_mapFloorOf.find(m_upDoc->f_Name().toStdString());
    const QString l_oFloor = l_itF == m_oCatalog.m_mapFloorOf.end() ? QStringLiteral("F03") : QString::fromStdString(l_itF->second);
    if (l_oFloor == m_oFloor) return;
    m_oFloor = l_oFloor;
    QFile l_oF(m_oScratch);
    const ojson l_jS{{"stage", l_oFloor.toStdString()}, {"battle3d", true}, {"actors3d", true}, {"scene", "stage"}, {"player", {{"equip", ojson::array({"sword"})}}}};
    if (!l_oF.open(QIODevice::WriteOnly) || l_oF.write(QByteArray::fromStdString(l_jS.dump())) < 0) { f_Warn(tr("%1 cannot be written: %2").arg(m_oScratch, l_oF.errorString())); return; }
    l_oF.close();
    QString l_oError;
    if (!m_pView->f_StartScenario(m_oScratch, l_oError)) f_Warn(l_oError);
    m_bGameUp = false;
    f_ShowPicture();
}

void cCinematicWindow::f_ShowPicture() { m_oPicture.start(40); }   // (typing: once, when it rests)

void cCinematicWindow::f_SeekTo(int l_iMs) {
    if (m_bPlaying) f_Play(false);
    m_pLine->f_SetHead(l_iMs);
    f_ShowPicture();
}

void cCinematicWindow::f_Play(bool l_bOn) {
    if (m_bPlaying == l_bOn) return;
    m_bPlaying = l_bOn;
    m_pPlay->setText(l_bOn ? tr("Pause") : tr("Play"));
    cCinemaSystem* l_pC = f_Cinema();
    if (!l_pC) return;
    if (l_bOn) {
        m_pHandButton->setChecked(false);
        if (!l_pC->f_Player().f_On() || m_pLine->f_Head() >= m_pLine->f_LengthMs()) m_pLine->f_SetHead(0);
        l_pC->f_Preview(m_upDoc->f_Plain(), m_oPick.m_iStep, m_pLine->f_Head(), false);
        m_pView->setFocus();   // (its keys: Enter goes on, up and down choose)
    } else l_pC->f_SetPaused(true);
}

void cCinematicWindow::f_Tick() {
    cCinemaSystem* l_pC = f_Cinema();
    if (!l_pC) return;
    if (!m_bGameUp) { m_bGameUp = true; f_ShowPicture(); return; }   // (it just came up)
    const cScenePlayer& l_oPlayer = l_pC->f_Player();
    if (m_bPlaying) {
        if (!l_oPlayer.f_On()) f_Play(false);
        else {
            if (l_oPlayer.f_StepIndex() != m_oPick.m_iStep) {   // the scene went on to another step: the time line follows
                m_oPick = sPick{};
                m_oPick.m_eKind = sPick::eKind::Step;
                m_oPick.m_iStep = l_oPlayer.f_StepIndex();
                f_ShowTree();
                f_ShowPanel();
            }
            m_pLine->f_SetHead(l_oPlayer.f_TimeMs());
        }
    }
    const char* l_arrWaits[] = {"", "", QT_TR_NOOP("waits for a key"), QT_TR_NOOP("waits for an answer"), QT_TR_NOOP("waits for the key in time"), QT_TR_NOOP("the fight")};
    const char* l_pszWait = m_bPlaying ? l_arrWaits[(int)l_oPlayer.f_State()] : "";
    m_pWhere->setText(QStringLiteral("%1 s / %2 s  %3").arg(m_pLine->f_Head() / 1000.0, 0, 'f', 2).arg(m_pLine->f_LengthMs() / 1000.0, 0, 'f', 2)
        .arg(l_pC->f_Waiting() ? tr("reading the figures...") : *l_pszWait ? tr(l_pszWait) : QString()));
}

}  // namespace cined
