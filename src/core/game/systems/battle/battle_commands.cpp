// battle_commands.cpp -- see battle_commands.h
#include "battle_commands.h"

#include <algorithm>

namespace toms {

void cBattleCommands::f_Reset() {
    m_eTurn = eHeroTurn::Wait;
    m_ePage = m_eBefore = eCommandPage::Main;
    m_iMain = m_iRow = m_iFoe = 0;
    m_strElement.clear();
}

void cBattleCommands::f_Open(int l_iFoe) {
    m_eTurn = eHeroTurn::Choose;
    m_ePage = eCommandPage::Main;
    m_iRow = 0;
    m_iFoe = l_iFoe;
    m_strElement.clear();
}

void cBattleCommands::f_Act() { m_eTurn = eHeroTurn::Act; m_ePage = eCommandPage::Main; }

void cBattleCommands::f_EndTurn() { m_eTurn = eHeroTurn::Wait; m_ePage = eCommandPage::Main; }

std::vector<sCommandRow> cBattleCommands::f_Rows(eCommandPage l_ePage) const {
    return m_fnRows && l_ePage != eCommandPage::Target ? m_fnRows(l_ePage, m_strElement) : std::vector<sCommandRow>();
}

void cBattleCommands::f_OpenPage(eCommandPage l_ePage) {
    m_ePage = l_ePage;
    m_iRow = 0;
    if (l_ePage != eCommandPage::Target && l_ePage != eCommandPage::Spells) m_strElement.clear();
    sCommandEvent l_oE;
    l_oE.m_eKind = sCommandEvent::eKind::Opened;
    f_Send(l_oE);
}

void cBattleCommands::f_PickMain(int l_iRow) {
    if (!f_Choosing()) return;
    const std::vector<sCommandRow> l_vR = f_Rows(eCommandPage::Main);
    if (l_iRow < 0 || l_iRow >= (int)l_vR.size()) return;
    m_ePage = eCommandPage::Main;
    m_iMain = l_iRow;
    f_Use(l_vR[(size_t)l_iRow]);
}

void cBattleCommands::f_PickRow(int l_iRow) {
    if (!f_Choosing() || m_ePage == eCommandPage::Main || m_ePage == eCommandPage::Target) return;
    const std::vector<sCommandRow> l_vR = f_Rows(m_ePage);
    if (l_iRow < 0 || l_iRow >= (int)l_vR.size()) return;
    m_iRow = l_iRow;
    f_Use(l_vR[(size_t)l_iRow]);
}

void cBattleCommands::f_Use(const sCommandRow& l_oR) {
    if (!l_oR.m_strWhy.empty()) {
        sCommandEvent l_oE;
        l_oE.m_eKind = sCommandEvent::eKind::Denied;
        l_oE.m_strWhy = l_oR.m_strWhy;
        f_Send(l_oE);
        return;
    }
    if (l_oR.m_bOpens) {
        const std::string l_strId = l_oR.m_strId;
        if (l_oR.m_eOpens == eCommandPage::Spells) m_strElement = l_strId;
        f_OpenPage(l_oR.m_eOpens);
        return;
    }
    const std::vector<int> l_vFoes = m_fnFoes ? m_fnFoes() : std::vector<int>();
    if (!l_oR.m_bAsksFoe) { f_Choose(l_oR, -1); return; }
    if (l_vFoes.empty()) return;
    if (l_vFoes.size() == 1) { f_Choose(l_oR, l_vFoes[0]); return; }   // nothing to choose
    m_oPending = l_oR;
    m_eBefore = m_ePage;
    if (std::find(l_vFoes.begin(), l_vFoes.end(), m_iFoe) == l_vFoes.end()) m_iFoe = l_vFoes[0];
    f_OpenPage(eCommandPage::Target);
}

void cBattleCommands::f_Choose(const sCommandRow& l_oR, int l_iFoe) {
    sCommandEvent l_oE;
    l_oE.m_eKind = sCommandEvent::eKind::Chosen;
    l_oE.m_oChoice = sCommandChoice{l_oR.m_eDo, l_oR.m_strId, l_iFoe};
    f_Send(l_oE);
}

void cBattleCommands::f_PickFoe(int l_iFoe) {
    if (!f_Choosing()) return;
    const std::vector<int> l_vFoes = m_fnFoes ? m_fnFoes() : std::vector<int>();
    if (std::find(l_vFoes.begin(), l_vFoes.end(), l_iFoe) == l_vFoes.end()) return;
    m_iFoe = l_iFoe;
    if (m_ePage == eCommandPage::Target) { const sCommandRow l_oR = m_oPending; f_Choose(l_oR, l_iFoe); return; }
    if (m_ePage != eCommandPage::Main && m_ePage != eCommandPage::Attack) return;   // (a spell or a potion is being picked)
    for (const sCommandRow& l_oR : f_Rows(eCommandPage::Attack)) {
        if (l_oR.m_bOpens || l_oR.m_eDo != eHeroCommand::Attack) continue;
        if (l_oR.m_strWhy.empty()) f_Choose(l_oR, l_iFoe);
        else f_Use(l_oR);   // says why not
        return;
    }
}

void cBattleCommands::f_MarkFoe(int l_iFoe) {
    if (!f_Choosing() || m_ePage != eCommandPage::Target) return;
    if (l_iFoe == m_iFoe) { f_PickFoe(l_iFoe); return; }
    const std::vector<int> l_vFoes = m_fnFoes ? m_fnFoes() : std::vector<int>();
    if (std::find(l_vFoes.begin(), l_vFoes.end(), l_iFoe) == l_vFoes.end()) return;
    m_iFoe = l_iFoe;
    sCommandEvent l_oE;
    l_oE.m_eKind = sCommandEvent::eKind::FoeMarked;
    l_oE.m_iFoe = l_iFoe;
    f_Send(l_oE);
}

void cBattleCommands::f_Move(int l_iDir) {
    if (!f_Choosing() || l_iDir == 0) return;
    sCommandEvent l_oE;
    if (m_ePage == eCommandPage::Target) {
        const std::vector<int> l_vFoes = m_fnFoes ? m_fnFoes() : std::vector<int>();
        if (l_vFoes.empty()) return;
        const int l_iN = (int)l_vFoes.size();
        const int l_iAt = (int)(std::find(l_vFoes.begin(), l_vFoes.end(), m_iFoe) - l_vFoes.begin());
        m_iFoe = l_vFoes[(size_t)(l_iAt >= l_iN ? 0 : ((l_iAt + l_iDir) % l_iN + l_iN) % l_iN)];
        l_oE.m_eKind = sCommandEvent::eKind::FoeMarked;
        l_oE.m_iFoe = m_iFoe;
    } else {
        const int l_iN = (int)f_Rows(m_ePage).size();
        if (l_iN == 0) return;
        int& l_iAt = m_ePage == eCommandPage::Main ? m_iMain : m_iRow;
        l_iAt = ((l_iAt + l_iDir) % l_iN + l_iN) % l_iN;
    }
    f_Send(l_oE);
}

void cBattleCommands::f_Confirm() {
    if (m_ePage == eCommandPage::Main) f_PickMain(m_iMain);
    else if (m_ePage == eCommandPage::Target) f_PickFoe(m_iFoe);
    else f_PickRow(m_iRow);
}

bool cBattleCommands::f_Back() {
    if (!f_Choosing() || m_ePage == eCommandPage::Main) return false;
    m_ePage = m_ePage == eCommandPage::Target ? m_eBefore : m_ePage == eCommandPage::Spells ? eCommandPage::Elements : eCommandPage::Main;
    m_iRow = 0;
    if (m_ePage != eCommandPage::Spells) m_strElement.clear();
    sCommandEvent l_oE;
    l_oE.m_eKind = sCommandEvent::eKind::Back;
    f_Send(l_oE);
    return true;
}

}  // namespace toms
