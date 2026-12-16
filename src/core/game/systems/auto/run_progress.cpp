// run_progress.cpp -- an auto-play run's simple log: written by the run, followed by the editor (run_progress.h)
#include "run_progress.h"

#include <cstdlib>
#include <iterator>

namespace toms {

namespace {
constexpr const char* g_pszFile = "progress.txt";   // name-ok (the simple log's file in a run folder)
constexpr const char* g_arrKinds[] = {"floor", "clear", "stop"};   // name-ok (the file's own words, eAutoProgress's order)

std::string f_OneLine(std::string l_strS) {   // (a tab or a line end would break the file's lines)
    for (char& l_cC : l_strS) if (l_cC == '\t' || l_cC == '\n' || l_cC == '\r') l_cC = ' ';
    return l_strS;
}
}  // namespace

std::string f_ProgressToLine(const sAutoProgress& l_oP) {
    std::string l_strL = std::to_string(l_oP.m_iGameMs) + "\t" + g_arrKinds[(int)l_oP.m_eKind] + "\t" + f_OneLine(l_oP.m_strFloor) + "\t";
    if (l_oP.m_eKind == eAutoProgress::Floor) return l_strL + std::to_string(l_oP.m_iLv) + "\t" + std::to_string(l_oP.m_iHp) + "\t" + std::to_string(l_oP.m_iMaxHp);
    return l_strL + f_OneLine(l_oP.m_strText);
}

bool f_ProgressFromLine(const std::string& l_strLine, sAutoProgress& l_oP) {
    std::vector<std::string> l_vF(1);
    for (char l_cC : l_strLine) {
        if (l_cC == '\t') l_vF.emplace_back();
        else if (l_cC != '\r') l_vF.back() += l_cC;
    }
    if (l_vF.size() < 4) return false;
    for (int l_iK = 0; l_iK < (int)std::size(g_arrKinds); l_iK++) {
        if (l_vF[1] != g_arrKinds[l_iK]) continue;
        l_oP = sAutoProgress{};
        l_oP.m_eKind = (eAutoProgress)l_iK;
        l_oP.m_iGameMs = std::atoi(l_vF[0].c_str());
        l_oP.m_strFloor = l_vF[2];
        if (l_oP.m_eKind != eAutoProgress::Floor) { l_oP.m_strText = l_vF[3]; return true; }
        if (l_vF.size() < 6) return false;
        l_oP.m_iLv = std::atoi(l_vF[3].c_str());
        l_oP.m_iHp = std::atoi(l_vF[4].c_str());
        l_oP.m_iMaxHp = std::atoi(l_vF[5].c_str());
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- the run
void cRunProgressWriter::f_Open(const std::string& l_strRunDir) {
    f_Close();
    m_nWritten = 0;
    if (!l_strRunDir.empty()) m_oFile.open(std::filesystem::u8path(l_strRunDir) / g_pszFile, std::ios::binary | std::ios::trunc);
}

void cRunProgressWriter::f_Follow(const std::vector<sAutoProgress>& l_vAll) {
    if (!m_oFile.is_open() || m_nWritten >= l_vAll.size()) return;
    for (; m_nWritten < l_vAll.size(); m_nWritten++) m_oFile << f_ProgressToLine(l_vAll[m_nWritten]) << '\n';
    m_oFile.flush();   // (a run ended by force still shows where it was)
}

void cRunProgressWriter::f_Close() { if (m_oFile.is_open()) m_oFile.close(); }

// ---------------------------------------------------------------- the editor
cRunProgressReader::cRunProgressReader(const std::string& l_strRunDir) : m_oPath(std::filesystem::u8path(l_strRunDir) / g_pszFile) {}

std::vector<sAutoProgress> cRunProgressReader::f_ReadNew() {
    std::vector<sAutoProgress> l_vNew;
    std::ifstream l_oF(m_oPath, std::ios::binary);
    if (!l_oF || !l_oF.seekg(m_llAt)) return l_vNew;
    const std::string l_strNew((std::istreambuf_iterator<char>(l_oF)), std::istreambuf_iterator<char>());
    size_t l_nFrom = 0;
    for (size_t l_nEnd = l_strNew.find('\n'); l_nEnd != std::string::npos; l_nFrom = l_nEnd + 1, l_nEnd = l_strNew.find('\n', l_nFrom)) {
        sAutoProgress l_oP;
        if (f_ProgressFromLine(l_strNew.substr(l_nFrom, l_nEnd - l_nFrom), l_oP)) l_vNew.push_back(l_oP);
    }
    m_llAt += (std::streamoff)l_nFrom;   // (a line half written: the next time)
    return l_vNew;
}

}  // namespace toms
