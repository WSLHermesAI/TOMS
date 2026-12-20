// AnimSetView.cpp -- the editor's animation set (AnimSetView.h).
#include "AnimSetView.h"

#include "anim_player.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include <algorithm>
#include <cmath>

namespace {
const char* const g_pszHand = "hand";
const char* const g_pszHandFar = "hand_far";

QString f_Tr(const char* l_pszText) { return QCoreApplication::translate("cAnimSetView", l_pszText); }
QString f_Qs(const std::string& l_strS) { return QString::fromStdString(l_strS); }
std::string f_U8(const QString& l_oS) { return l_oS.toStdString(); }

bool f_ReadText(const QString& l_oPath, std::string& l_strOut, QString* l_pError) {
    QFile l_oF(l_oPath);
    if (!l_oF.open(QIODevice::ReadOnly)) {
        if (l_pError) *l_pError = f_Tr("cannot read %1").arg(QDir::toNativeSeparators(l_oPath));
        return false;
    }
    l_strOut = l_oF.readAll().toStdString();
    return true;
}

float f_ClipTime(const toms::anim::sClip& l_oC, float l_fT) {   // a looping clip goes round; a one-shot holds its end
    const float l_fD = l_oC.f_Duration();
    if (l_fD <= 0.0f) return 0.0f;
    return l_oC.m_iPlayCount < 0 ? std::fmod(std::max(0.0f, l_fT), l_fD) : std::min(l_fT, l_fD);
}

void f_Draw(const toms::anim::sClip* l_pClip, float l_fT, const glm::mat3& l_mat3Place, const toms::anim::sAtlasSet& l_oAtlases,
            toms::anim::sDrawList& l_oOut) {
    if (!l_pClip) return;
    std::vector<toms::anim::sNodePose> l_vPoses;
    toms::anim::f_Evaluate(*l_pClip, f_ClipTime(*l_pClip, l_fT), l_vPoses);
    toms::anim::f_AppendDraws(*l_pClip, l_vPoses, l_oAtlases, l_mat3Place, nullptr, l_oOut);
}
}  // namespace

QString cAnimSetView::f_RoleName(eRole l_eRole) {
    switch (l_eRole) {
        case eRole::eCharacter: return f_Tr("Character");
        case eRole::eHeld: return f_Tr("Weapon");
        case eRole::eHeldFar: return f_Tr("Far-Hand Weapon");
    }
    return QString();
}

bool cAnimSetView::f_LoadSet(const QString& l_oPath, QString* l_pError) {
    std::string l_strText, l_strErr;
    toms::anim::sAnimSet l_oSet;
    if (!f_ReadText(l_oPath, l_strText, l_pError)) return false;
    if (!toms::anim::f_ParseAnimSet(l_strText, l_oSet, &l_strErr)) {
        if (l_pError) *l_pError = QDir::toNativeSeparators(l_oPath) + QStringLiteral(": ") + f_Qs(l_strErr);
        return false;
    }
    const toms::anim::sAnimSet l_oAbs = toms::anim::f_Resolved(l_oSet, f_U8(QFileInfo(l_oPath).absoluteFilePath()));
    f_Clear();
    m_oSetPath = QFileInfo(l_oPath).absoluteFilePath();
    m_arrPaths[int(eRole::eCharacter)] = f_Qs(l_oAbs.m_strCharacter);
    m_arrPaths[int(eRole::eHeld)] = f_Qs(l_oAbs.m_strHeld);
    m_arrPaths[int(eRole::eHeldFar)] = f_Qs(l_oAbs.m_strHeldFar);
    return true;
}

bool cAnimSetView::f_SaveSet(const QString& l_oPath, QString* l_pError) {
    const std::string l_strSet = f_U8(QFileInfo(l_oPath).absoluteFilePath());
    toms::anim::sAnimSet l_oSet;
    l_oSet.m_strCharacter = toms::anim::f_RelativeTo(f_U8(m_arrPaths[int(eRole::eCharacter)]), l_strSet);
    l_oSet.m_strHeld = toms::anim::f_RelativeTo(f_U8(m_arrPaths[int(eRole::eHeld)]), l_strSet);
    l_oSet.m_strHeldFar = toms::anim::f_RelativeTo(f_U8(m_arrPaths[int(eRole::eHeldFar)]), l_strSet);
    QSaveFile l_oF(l_oPath);
    const std::string l_strJson = toms::anim::f_AnimSetToJson(l_oSet);
    if (!l_oF.open(QIODevice::WriteOnly) || l_oF.write(l_strJson.data(), qint64(l_strJson.size())) != qint64(l_strJson.size()) || !l_oF.commit()) {
        if (l_pError) *l_pError = f_Tr("cannot write %1").arg(QDir::toNativeSeparators(l_oPath));
        return false;
    }
    m_oSetPath = QFileInfo(l_oPath).absoluteFilePath();
    return true;
}

void cAnimSetView::f_Clear() {
    m_oSetPath.clear();
    for (int l_iR = 0; l_iR < g_iRoles; l_iR++) {
        m_arrPaths[l_iR].clear();
        m_arrParts[l_iR] = sPart();
    }
    m_eRole = eRole::eCharacter;
}

bool cAnimSetView::f_LoadCompanions(QString* l_pError) {
    bool l_bOk = true;
    for (int l_iR = 0; l_iR < g_iRoles; l_iR++) {
        const eRole l_eR = eRole(l_iR);
        if (l_eR == m_eRole) { m_arrParts[l_iR] = sPart(); continue; }   // the document
        QString l_oErr;
        if (!f_LoadPart(l_eR, m_arrPaths[l_iR], &l_oErr) && l_bOk) {
            if (l_pError) *l_pError = l_oErr;
            l_bOk = false;
        }
    }
    return l_bOk;
}

bool cAnimSetView::f_LoadPart(eRole l_eRole, const QString& l_oAbs, QString* l_pError) {
    sPart l_oPart;
    if (!l_oAbs.isEmpty()) {
        std::string l_strText, l_strErr;
        if (!f_ReadText(l_oAbs, l_strText, l_pError)) return false;
        if (!toms::anim::f_ParseAnim(l_strText, l_oPart.m_oFile, &l_strErr)) {
            if (l_pError) *l_pError = QDir::toNativeSeparators(l_oAbs) + QStringLiteral(": ") + f_Qs(l_strErr);
            return false;
        }
        l_oPart.m_oPath = QFileInfo(l_oAbs).absoluteFilePath();
        const QDir l_oDir = QFileInfo(l_oAbs).absoluteDir();
        for (const toms::anim::sAtlasRef& l_oRef : l_oPart.m_oFile.m_vAtlases) {   // its sprites come from its own atlases
            sAtlas l_oA;
            l_oA.m_oPath = QDir::cleanPath(l_oDir.filePath(f_Qs(l_oRef.m_strPath)));
            l_oA.m_strId = l_oRef.m_strId.empty() ? toms::anim::f_DefaultAtlasId(l_oRef.m_strPath) : l_oRef.m_strId;
            std::string l_strAtlas;
            if (f_ReadText(l_oA.m_oPath, l_strAtlas, nullptr)) l_oA.m_bOk = toms::f_ParseAtlas(l_strAtlas, l_oA.m_oAtlas, nullptr);
            l_oPart.m_vAtlases.push_back(std::move(l_oA));
        }
    }
    m_arrPaths[int(l_eRole)] = l_oPart.m_oPath;
    m_arrParts[int(l_eRole)] = std::move(l_oPart);
    return true;
}

std::vector<std::tuple<std::string, std::string, const toms::sAtlasFile*>> cAnimSetView::f_Atlases() const {
    std::vector<std::tuple<std::string, std::string, const toms::sAtlasFile*>> l_vOut;
    for (const sPart& l_oP : m_arrParts)
        for (const sAtlas& l_oA : l_oP.m_vAtlases)
            if (l_oA.m_bOk) l_vOut.emplace_back(l_oA.m_strId, f_U8(l_oA.m_oPath), &l_oA.m_oAtlas);
    return l_vOut;
}

const toms::anim::sClip* cAnimSetView::f_HeldClipFor(const toms::anim::sAnimFile& l_oFile, const std::string& l_strName) {
    if (const toms::anim::sClip* l_pC = l_oFile.f_Find(l_strName)) return l_pC;
    return l_oFile.f_Find(toms::anim::g_pszHeldIdleClip);
}

bool cAnimSetView::f_CharacterAround(const std::string& l_strName, float l_fT, const glm::mat3& l_mat3Place, const char* l_pszHand,
                                     const toms::anim::sClip*& l_pClip, std::vector<toms::anim::sNodePose>& l_vPoses, glm::mat3& l_mat3Char) const {
    const sPart& l_oC = m_arrParts[int(eRole::eCharacter)];
    if (l_oC.m_oPath.isEmpty()) return false;
    l_pClip = l_oC.m_oFile.f_Find(l_strName);
    if (!l_pClip) l_pClip = l_oC.m_oFile.f_Find(toms::anim::g_pszHeldIdleClip);
    if (!l_pClip) return false;
    toms::anim::f_Evaluate(*l_pClip, f_ClipTime(*l_pClip, l_fT), l_vPoses);
    glm::mat3 l_mat3Hand;
    if (!toms::anim::f_AttachPlacement(l_vPoses, l_pszHand, glm::mat3(1.0f), l_mat3Hand)) return false;
    l_mat3Char = l_mat3Place * glm::inverse(l_mat3Hand);
    return true;
}

void cAnimSetView::f_AppendBefore(const std::string& l_strName, float l_fT, const std::vector<toms::anim::sNodePose>& l_vDocPoses,
                                  const glm::mat3& l_mat3Place, const toms::anim::sAtlasSet& l_oAtlases, toms::anim::sDrawList& l_oOut) const {
    const sPart& l_oFar = m_arrParts[int(eRole::eHeldFar)];
    glm::mat3 l_mat3At;
    if (m_eRole == eRole::eCharacter) {   // the far-hand weapon, behind the character
        if (!l_oFar.m_oPath.isEmpty() && toms::anim::f_AttachPlacement(l_vDocPoses, g_pszHandFar, l_mat3Place, l_mat3At))
            f_Draw(f_HeldClipFor(l_oFar.m_oFile, l_strName), l_fT, l_mat3At, l_oAtlases, l_oOut);
        return;
    }
    if (m_eRole == eRole::eHeld) {   // the document is the weapon: the far weapon, then the character, behind it
        const toms::anim::sClip* l_pChar = nullptr;
        std::vector<toms::anim::sNodePose> l_vPoses;
        glm::mat3 l_mat3Char;
        if (!f_CharacterAround(l_strName, l_fT, l_mat3Place, g_pszHand, l_pChar, l_vPoses, l_mat3Char)) return;
        if (!l_oFar.m_oPath.isEmpty() && toms::anim::f_AttachPlacement(l_vPoses, g_pszHandFar, l_mat3Char, l_mat3At))
            f_Draw(f_HeldClipFor(l_oFar.m_oFile, l_strName), l_fT, l_mat3At, l_oAtlases, l_oOut);
        toms::anim::f_AppendDraws(*l_pChar, l_vPoses, l_oAtlases, l_mat3Char, nullptr, l_oOut);
    }
}

void cAnimSetView::f_AppendAfter(const std::string& l_strName, float l_fT, const std::vector<toms::anim::sNodePose>& l_vDocPoses,
                                 const glm::mat3& l_mat3Place, const toms::anim::sAtlasSet& l_oAtlases, toms::anim::sDrawList& l_oOut) const {
    const sPart& l_oHeld = m_arrParts[int(eRole::eHeld)];
    glm::mat3 l_mat3At;
    if (m_eRole == eRole::eCharacter) {   // the weapon at the hand, in front
        if (!l_oHeld.m_oPath.isEmpty() && toms::anim::f_AttachPlacement(l_vDocPoses, g_pszHand, l_mat3Place, l_mat3At))
            f_Draw(f_HeldClipFor(l_oHeld.m_oFile, l_strName), l_fT, l_mat3At, l_oAtlases, l_oOut);
        return;
    }
    if (m_eRole == eRole::eHeldFar) {   // the document is the far weapon: the character and the near weapon in front of it
        const toms::anim::sClip* l_pChar = nullptr;
        std::vector<toms::anim::sNodePose> l_vPoses;
        glm::mat3 l_mat3Char;
        if (!f_CharacterAround(l_strName, l_fT, l_mat3Place, g_pszHandFar, l_pChar, l_vPoses, l_mat3Char)) return;
        toms::anim::f_AppendDraws(*l_pChar, l_vPoses, l_oAtlases, l_mat3Char, nullptr, l_oOut);
        if (!l_oHeld.m_oPath.isEmpty() && toms::anim::f_AttachPlacement(l_vPoses, g_pszHand, l_mat3Char, l_mat3At))
            f_Draw(f_HeldClipFor(l_oHeld.m_oFile, l_strName), l_fT, l_mat3At, l_oAtlases, l_oOut);
    }
}
