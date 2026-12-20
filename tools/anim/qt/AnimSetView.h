// AnimSetView.h -- the animation set the editor has open (docs/engine/05_ANIMATION.md "Animation sets"; anim_set.h): a
// character file and the weapons it holds, edited together but saved apart (the owner, 2026-12-20: "import the character
// and the weapon in the anim editor and make them one animation set").
//
// The document is one file of the set (its role: the character, or a weapon). The set's other files are its
// companions: loaded with their atlases, never edited here, drawn around the document's clip as the game draws them
// (CharacterRig): the far-hand weapon behind the character, the weapon at `hand` in front. When the document is a weapon,
// the character is drawn so that its hand sits at the weapon's origin (the weapon keeps its own units).
#pragma once

#include <QString>

#include <string>
#include <tuple>
#include <vector>

#include <glm/glm.hpp>

#include "anim_clip.h"
#include "anim_set.h"
#include "atlas_file.h"

namespace toms::anim {
struct sAtlasSet;
struct sDrawList;
}  // namespace toms::anim

class cAnimSetView {
public:
    enum class eRole { eCharacter = 0, eHeld = 1, eHeldFar = 2 };   // which file of the set the document is
    static constexpr int g_iRoles = 3;
    struct sAtlas {
        std::string m_strId;
        QString m_oPath;   // absolute
        toms::sAtlasFile m_oAtlas;
        bool m_bOk = false;
    };
    struct sPart {
        QString m_oPath;   // absolute; "" = none
        toms::anim::sAnimFile m_oFile;
        std::vector<sAtlas> m_vAtlases;
    };

    // ---- the set file ----
    bool f_LoadSet(const QString& l_oPath, QString* l_pError);   // the files absolute; nothing is loaded yet
    bool f_SaveSet(const QString& l_oPath, QString* l_pError);   // the paths written relative to it
    void f_Clear();                                             // no set, no companions
    bool f_HasSet() const { return !m_oSetPath.isEmpty() || !f_PathOf(eRole::eCharacter).isEmpty(); }
    QString f_SetPath() const { return m_oSetPath; }
    QString f_PathOf(eRole l_eRole) const { return m_arrPaths[int(l_eRole)]; }
    void f_SetPathOf(eRole l_eRole, const QString& l_oAbs) { m_arrPaths[int(l_eRole)] = l_oAbs; }
    eRole f_Role() const { return m_eRole; }
    void f_SetRole(eRole l_eRole) { m_eRole = l_eRole; }
    static QString f_RoleName(eRole l_eRole);

    // ---- the companions: the set's files other than the document ----
    // Loads every role's file but the document's (the set's paths); false and `error` on the first that fails.
    bool f_LoadCompanions(QString* l_pError);
    bool f_LoadPart(eRole l_eRole, const QString& l_oAbs, QString* l_pError);   // "" = none
    const sPart& f_Part(eRole l_eRole) const { return m_arrParts[int(l_eRole)]; }
    // Every companion's loaded atlas (id, absolute path, atlas), for the viewport's textures.
    std::vector<std::tuple<std::string, std::string, const toms::sAtlasFile*>> f_Atlases() const;

    // ---- drawing, as the game does ----
    // What comes before the document's clip (behind it) and after it (in front), for its clip `name` at time `t`, the
    // document's poses `docPoses` placed by `place`.
    void f_AppendBefore(const std::string& l_strName, float l_fT, const std::vector<toms::anim::sNodePose>& l_vDocPoses,
                        const glm::mat3& l_mat3Place, const toms::anim::sAtlasSet& l_oAtlases, toms::anim::sDrawList& l_oOut) const;
    void f_AppendAfter(const std::string& l_strName, float l_fT, const std::vector<toms::anim::sNodePose>& l_vDocPoses,
                       const glm::mat3& l_mat3Place, const toms::anim::sAtlasSet& l_oAtlases, toms::anim::sDrawList& l_oOut) const;
    // A weapon's clip for a state: its own, else its idle (it holds it; the hand moves it).
    static const toms::anim::sClip* f_HeldClipFor(const toms::anim::sAnimFile& l_oFile, const std::string& l_strName);

private:
    QString m_oSetPath;
    QString m_arrPaths[g_iRoles];
    sPart m_arrParts[g_iRoles];
    eRole m_eRole = eRole::eCharacter;

    // The character's clip for `name` (else its idle) evaluated at t, and the place that puts its node `hand` (or
    // `hand_far`) at `place` (where the document, a weapon, is drawn). False: no character companion.
    bool f_CharacterAround(const std::string& l_strName, float l_fT, const glm::mat3& l_mat3Place, const char* l_pszHand,
                           const toms::anim::sClip*& l_pClip, std::vector<toms::anim::sNodePose>& l_vPoses, glm::mat3& l_mat3Char) const;
};
