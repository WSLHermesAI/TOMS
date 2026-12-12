// game_ui_system_magic.cpp -- the battle screen's magic, part of cGameUi (see game_ui_system.h; docs/gameplay/33_MAGIC.md):
// the hero's MP under his HP, the Magic button, and the spellbook: its elements, then the element's five spells, each with its
// MP (a spell not learned yet says the level it comes at; one he cannot pay for is gray and cannot be picked).
#include "game_ui_system.h"
#include "text_keys.h"     // toms::<GROUP>_TEXT: every line of text by its key
#include "field_keys.h"    // toms::field: every data field by its constant
#include "game_helpers.h"  // f_TrParam

#include <string>

using namespace toms::game_detail;

void toms::cGameUi::f_FillMagicUi(toms::sUiBattle& l_oB) const {
    const toms::cLocale& l_oL = m_oLocale;
    const toms::cMagicBook& l_oBook = m_oTuning.m_oMagic;
    l_oB.m_bMagicShown = m_oBattleSys.f_MagicShown();
    if (!l_oB.m_bMagicShown) return;
    const int l_iMp = m_oProgress.f_Mp(), l_iMaxMp = m_oProgress.f_MaxMp();
    l_oB.m_fPlayerMpPct = l_iMaxMp > 0 ? 100.0f * (float)l_iMp / (float)l_iMaxMp : 0.0f;
    l_oB.m_strPlayerMpText = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszMp) + " " + std::to_string(l_iMp) + "/" + std::to_string(l_iMaxMp);
    l_oB.m_strMagicButton = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszButton);
    l_oB.m_bMagicOpen = m_oCs.m_bMagicOpen;
    l_oB.m_bMagicOff = !m_oCs.m_bMagicOpen && !m_oBattleSys.f_MagicUsable();
    if (!m_oCs.m_bMagicOpen) return;
    l_oB.m_strMagicBack = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszClose);
    l_oB.m_strMagicHint = l_oB.m_strPlayerMpText;
    const toms::sElementDef* l_pEl = l_oBook.f_Element(m_oCs.m_strMagicElement);
    if (!l_pEl) {   // the first page: the elements, each with how many of its spells are learned
        l_oB.m_strMagicTitle = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszTitle);
        for (const toms::sElementDef& l_oE : l_oBook.f_Elements()) {
            toms::sUiRow l_oR;
            l_oR.m_strLabel = l_oL.f_Tr(l_oE.m_strNameKey);
            int l_iKnown = 0, l_iFirst = 0;
            const std::vector<const toms::sSpellDef*> l_vS = l_oBook.f_SpellsOf(l_oE.m_strId);
            for (const toms::sSpellDef* l_pS : l_vS) {
                if (l_oBook.f_Learned(*l_pS, m_oPl.m_iLv)) l_iKnown++;
                else if (l_iFirst == 0) l_iFirst = l_pS->m_iLearnLv;
            }
            l_oR.m_strSub = l_iKnown > 0 ? std::to_string(l_iKnown) + "/" + std::to_string((int)l_vS.size())
                                         : f_TrParam(l_oL.f_Tr(toms::MAGIC_TEXT::g_pszLearnAt), toms::field::g_pszN, std::to_string(l_iFirst));
            l_oR.m_bEnabled = l_iKnown > 0;
            l_oB.m_vMagicRows.push_back(l_oR);
        }
        return;
    }
    l_oB.m_strMagicTitle = l_oL.f_Tr(toms::MAGIC_TEXT::g_pszTitle) + " - " + l_oL.f_Tr(l_pEl->m_strNameKey);
    for (const toms::sSpellDef* l_pS : l_oBook.f_SpellsOf(l_pEl->m_strId)) {   // its spells, by level
        toms::sUiRow l_oR;
        l_oR.m_strLabel = l_oL.f_Tr(l_pS->m_strNameKey);
        const std::string l_strCost = f_TrParam(l_oL.f_Tr(toms::MAGIC_TEXT::g_pszMpCost), toms::field::g_pszN, std::to_string(l_pS->m_iMp));
        if (!l_oBook.f_Learned(*l_pS, m_oPl.m_iLv)) {
            l_oR.m_strSub = f_TrParam(l_oL.f_Tr(toms::MAGIC_TEXT::g_pszLearnAt), toms::field::g_pszN, std::to_string(l_pS->m_iLearnLv));
            l_oR.m_bEnabled = false;
        } else if (l_iMp < l_pS->m_iMp) {
            l_oR.m_strSub = l_strCost + "  " + l_oL.f_Tr(toms::MAGIC_TEXT::g_pszNotEnough);
            l_oR.m_bEnabled = false;
        } else {
            l_oR.m_strSub = l_strCost;
            l_oR.m_bEnabled = true;
        }
        l_oB.m_vMagicRows.push_back(l_oR);
    }
}

void toms::cGameUi::f_MagicPick(int l_iRow) {
    if (!m_oCs.m_bMagicOpen || l_iRow < 0) return;
    const toms::cMagicBook& l_oBook = m_oTuning.m_oMagic;
    if (!l_oBook.f_Element(m_oCs.m_strMagicElement)) {   // an element: its spells
        if (l_iRow < (int)l_oBook.f_Elements().size()) m_oBattleSys.f_MagicPickElement(l_oBook.f_Elements()[(size_t)l_iRow].m_strId);
        return;
    }
    const std::vector<const toms::sSpellDef*> l_vS = l_oBook.f_SpellsOf(m_oCs.m_strMagicElement);
    if (l_iRow < (int)l_vS.size()) m_oBattleSys.f_MagicCast(l_vS[(size_t)l_iRow]->m_strId);   // (not learned, too dear: nothing)
}
