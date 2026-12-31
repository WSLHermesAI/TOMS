// scene_fields.cpp -- the rows of the property panel for a cue, a step, a person and the scene itself (property_panel.h).
#include "property_panel.h"

#include "cinema_names.h"
#include "field_keys.h"

#include <QCoreApplication>
#include <QRegularExpression>

#include <iterator>

namespace cined {
namespace {

using namespace toms;

QString tr(const char* l_pszText) { return QCoreApplication::translate("cined", l_pszText); }

template <typename T> QStringList f_All(const T& l_oNames) {
    QStringList l_vOut;
    for (const auto& l_oN : l_oNames) l_vOut << QString::fromStdString(std::string(l_oN));
    return l_vOut;
}

QStringList f_Sounds(const sCatalog& l_oCat, const char* l_pszStart) { return f_All(l_oCat.m_oNames.m_setSounds).filter(QRegularExpression(QStringLiteral("^") + QString::fromLatin1(l_pszStart))); }

std::string f_Word(const ojson& l_jIn, const char* l_pszKey) { return l_jIn.is_object() && l_jIn.contains(l_pszKey) && l_jIn[l_pszKey].is_string() ? l_jIn[l_pszKey].get<std::string>() : std::string(); }

const char* const g_arrSigns[] = {"!", "!!", "？", "……", "♪", "♥"};

}  // namespace

std::vector<sField> f_CueFields(eSceneTrack l_eTrack, const ojson& l_jCue, const sCatalog& l_oCat, const sFieldNames& l_oN) {
    std::vector<sField> l_vF = {{field::g_pszAt, tr("At (ms)"), eField::Whole}};
    auto l_fnAdd = [&](const char* l_pszKey, const QString& l_oLabel, eField l_eKind, const QStringList& l_vOptions = {}, const QString& l_oTip = {}) { l_vF.push_back({l_pszKey, l_oLabel, l_eKind, l_vOptions, l_oTip}); };
    if (l_eTrack == eSceneTrack::Camera) {
        const std::string l_strShot = f_Word(l_jCue, field::g_pszShot);
        const bool l_bOwn = l_strShot == cinema_shot::g_pszFree || l_strShot == cinema_shot::g_pszPath;
        l_fnAdd(field::g_pszShot, tr("Shot"), eField::Pick, f_All(cinema_shot::g_arrAll),
                tr("wide: everybody; two: across two people; shoulder: over the second's shoulder to the first; close: a face; low: from below; follow: behind somebody; orbit: round them; path: along points; free: exactly this eye"));
        l_fnAdd(field::g_pszOf, tr("Looks at"), eField::Names, l_oN.m_vSpots, tr("names with commas; the first one matters most"));
        l_fnAdd(field::g_pszCut, tr("Cut (no gliding)"), eField::Flag);
        l_fnAdd(field::g_pszMs, tr("Glides (ms)"), eField::Whole);
        if (!l_bOwn) {
            l_fnAdd(field::g_pszDist, tr("Distance (x)"), eField::Number, {}, tr("1: just as far as everybody fits"));
            l_fnAdd(field::g_pszTurn, tr("Turned (degrees)"), eField::Number);
            l_fnAdd(field::g_pszSide, tr("Side (1 / -1)"), eField::Whole);
            l_fnAdd(field::g_pszHeight, tr("Eye height (m)"), eField::Number);
            if (l_strShot == cinema_shot::g_pszOrbit) l_fnAdd("deg", tr("Goes round (degrees)"), eField::Number);
        } else {
            if (l_strShot == cinema_shot::g_pszFree) l_fnAdd("eye", tr("Eye"), eField::Point);
            l_fnAdd("look", tr("Looks to"), eField::Point);
        }
        l_fnAdd("fov", tr("Angle (degrees)"), eField::Number);
        l_fnAdd(field::g_pszShake, tr("Shake (m)"), eField::Number);
    } else if (l_eTrack == eSceneTrack::Actor) {
        const std::string l_strDo = f_Word(l_jCue, field::g_pszDo);
        const bool l_bGoes = l_strDo == cinema_do::g_pszWalk || l_strDo == cinema_do::g_pszRun || l_strDo == cinema_do::g_pszPut;
        l_fnAdd(field::g_pszWho, tr("Who"), eField::Pick, l_oN.m_vPeople);
        l_fnAdd(field::g_pszDo, tr("Does"), eField::Pick, f_All(cinema_do::g_arrAll));
        if (l_bGoes || l_strDo == cinema_do::g_pszFace) l_fnAdd(field::g_pszTo, tr("To"), eField::Pick, l_oN.m_vSpots);
        if (l_bGoes) l_fnAdd(field::g_pszStop, tr("Stops before (m)"), eField::Number);
        if (l_bGoes && l_strDo != cinema_do::g_pszPut) l_fnAdd(field::g_pszSpeed, tr("Speed (m/s)"), eField::Number);
        if (l_strDo == cinema_do::g_pszFace) l_fnAdd(field::g_pszTurn, tr("Turned (degrees)"), eField::Number);
        if (l_strDo == cinema_do::g_pszClip) { l_fnAdd(field::g_pszClip, tr("Animation"), eField::Pick, l_oN.m_vClips); l_fnAdd(field::g_pszHoldPose, tr("Keeps its last pose"), eField::Flag); }
        if (l_strDo == cinema_do::g_pszShow || l_strDo == cinema_do::g_pszHide) { l_fnAdd(field::g_pszPart, tr("Only this part (weapon, rope)"), eField::Text); l_fnAdd(field::g_pszMs, tr("Fade (0: at once)"), eField::Whole); }
        if (l_strDo == cinema_do::g_pszTilt) { l_fnAdd(field::g_pszTilt, tr("Tilted: forward, sideways (degrees)"), eField::Pair); l_fnAdd(field::g_pszMs, tr("Takes (ms)"), eField::Whole); }
        if (l_strDo == cinema_do::g_pszSign) { l_fnAdd(field::g_pszSign, tr("Sign"), eField::Pick, f_All(g_arrSigns)); l_fnAdd(field::g_pszMs, tr("Shown (ms)"), eField::Whole); }
    } else if (l_eTrack == eSceneTrack::Words) {
        l_fnAdd(field::g_pszWho, tr("Who"), eField::Pick, l_oN.m_vPeople, tr("empty: told by nobody"));
        l_fnAdd("text.zh_TW", tr("Subtitle (Chinese)"), eField::LongText);
        l_fnAdd("text.en", tr("Subtitle (English)"), eField::LongText);
    } else if (l_eTrack == eSceneTrack::Effect) {
        l_fnAdd(field::g_pszFx, tr("Effect"), eField::Pick, f_All(l_oCat.m_oNames.m_setEffects));
        l_fnAdd(field::g_pszOn, tr("On"), eField::Pick, l_oN.m_vSpots);
        l_fnAdd("bone", tr("Part of the body"), eField::Text);
        l_fnAdd(field::g_pszHeight, tr("Height (m)"), eField::Number);
        l_fnAdd(field::g_pszScale, tr("Size (x)"), eField::Number);
        l_fnAdd(field::g_pszDo, tr("Or the picture"), eField::Pick, {QString::fromLatin1(cinema_word::g_pszFade)});
        l_fnAdd(field::g_pszTo, tr("Fade to (1 black, 0 back)"), eField::Number);
        l_fnAdd(field::g_pszMs, tr("Fade (ms)"), eField::Whole);
    } else if (l_eTrack == eSceneTrack::Sound) {
        l_fnAdd(field::g_pszSound, tr("Sound"), eField::Pick, f_Sounds(l_oCat, "sfx"));
        l_fnAdd(field::g_pszMusic, tr("Or music"), eField::Pick, f_Sounds(l_oCat, "music"));
        l_fnAdd(field::g_pszStop, tr("Or the music stops"), eField::Flag);
        l_fnAdd(field::g_pszVolume, tr("Volume"), eField::Number);
        l_fnAdd(field::g_pszPitch, tr("Pitch"), eField::Number);
        l_fnAdd(field::g_pszMs, tr("Fade (ms)"), eField::Whole);
    } else {
        l_fnAdd(field::g_pszType, tr("Story action"), eField::Pick, {QStringLiteral("rescue"), QStringLiteral("setFlag"), QStringLiteral("addGold"), QStringLiteral("addStat"), QStringLiteral("giveItem")});
    }
    return l_vF;
}

std::vector<sField> f_StepFields(const ojson& l_jStep, const sFieldNames& l_oN) {
    const QStringList l_vNext = l_oN.m_vSteps + QStringList{QString::fromLatin1(cinema_word::g_pszEnd)};
    std::vector<sField> l_vF = {{field::g_pszId, tr("Name"), eField::Text},
        {field::g_pszEnd, tr("Goes on when"), eField::Pick, f_All(cinema_end::g_arrAll), tr("time: by itself; press: a key; choice: an answer; play: a key in time; fight: the fight is won")},
        {field::g_pszMs, tr("At least (ms)"), eField::Whole},
        {field::g_pszNext, tr("Then to"), eField::Pick, l_vNext, tr("empty: the next step")},
        {field::g_pszPlace, tr("Where"), eField::Pick, {QString::fromLatin1(cinema_word::g_pszFloor)}, tr("floor: on the tower's floor, before the scene's own place; empty: the scene's place")},
        {field::g_pszAgain, tr("After a lost fight: from here"), eField::Flag}};
    if (f_Word(l_jStep, field::g_pszEnd) == cinema_end::g_pszPlay) {
        l_vF.push_back({"play.ms", tr("The play's time (ms)"), eField::Whole});
        l_vF.push_back({"play.from", tr("Good from (0-1)"), eField::Number});
        l_vF.push_back({"play.to", tr("Good to (0-1)"), eField::Number});
        l_vF.push_back({"good.next", tr("In time: to"), eField::Pick, l_vNext});
        l_vF.push_back({"late.next", tr("Missed: to"), eField::Pick, l_vNext});
    }
    if (f_Word(l_jStep, field::g_pszEnd) == cinema_end::g_pszFight) l_vF.push_back({field::g_pszWatch, tr("Who stands by"), eField::Names, l_oN.m_vPeople});
    return l_vF;
}

std::vector<sField> f_PersonFields(const sCatalog& l_oCat, const sFieldNames& l_oN) {
    return {{field::g_pszActor, tr("Figure"), eField::Pick, QStringList{QString::fromLatin1(cinema_word::g_pszHero)} + f_All(l_oCat.m_oNames.m_setActors), tr("@hero: the player's, with the weapon he holds")},
        {field::g_pszAt, tr("Stands at"), eField::Pick, l_oN.m_vSpots},
        {field::g_pszFace, tr("Looks at"), eField::Pick, l_oN.m_vSpots},
        {field::g_pszClip, tr("Animation at rest"), eField::Pick, l_oN.m_vClips},
        {field::g_pszHeight, tr("Size (m)"), eField::Number},
        {field::g_pszHidden, tr("Not there at first"), eField::Flag},
        {"name.zh_TW", tr("Name (Chinese)"), eField::Text, {}, tr("empty: the monster's own name")},
        {"name.en", tr("Name (English)"), eField::Text},
        {field::g_pszColor, tr("The name's color"), eField::Color}};
}

std::vector<sField> f_SceneFields(const sCatalog& l_oCat) {
    return {{"title.zh_TW", tr("Title (Chinese)"), eField::Text}, {"title.en", tr("Title (English)"), eField::Text},
        {field::g_pszPlace, tr("Place"), eField::Pick, f_All(l_oCat.m_oNames.m_setPlaces), tr("a battle place; empty: the one of the floor's look")}};
}

}  // namespace cined
