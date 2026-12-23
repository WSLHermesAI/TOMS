// actor_file.cpp -- see actor_file.h.
#include "actor_file.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace toms::next {

namespace { constexpr size_t g_nMaxUndo = 200; }

bool cActorFile::f_Open(const std::string& l_strPath, std::string& l_strError) {
    std::ifstream l_oIn(l_strPath, std::ios::binary);
    if (!l_oIn) { l_strError = "Cannot read " + l_strPath; return false; }
    std::stringstream l_oS;
    l_oS << l_oIn.rdbuf();
    const nlohmann::json l_jFile = nlohmann::json::parse(l_oS.str(), nullptr, false);
    if (l_jFile.is_discarded()) { l_strError = l_strPath + " is not valid JSON"; return false; }
    if (!m_oBook.f_Load(l_jFile, &l_strError)) return false;
    m_bCrLf = l_oS.str().find("\r\n") != std::string::npos;
    m_strPath = l_strPath;
    m_jSaved = m_oBook.f_Json();
    m_vUndo.clear();
    m_vRedo.clear();
    return true;
}

// Written beside it first, then put in its place: a full disk never leaves half a file.
bool cActorFile::f_Save(std::string& l_strError) {
    std::string l_strText = m_oBook.f_Text();
    if (m_bCrLf) {
        std::string l_strOut;
        for (char l_cC : l_strText) { if (l_cC == '\n') l_strOut += '\r'; l_strOut += l_cC; }
        l_strText.swap(l_strOut);
    }
    const std::string l_strTmp = m_strPath + ".tmp";
    {
        std::ofstream l_oOut(l_strTmp, std::ios::binary | std::ios::trunc);
        l_oOut << l_strText;
        if (!l_oOut.flush()) { l_strError = "Cannot write " + l_strTmp; return false; }
    }
    std::error_code l_oEc;
    std::filesystem::rename(l_strTmp, m_strPath, l_oEc);
    if (l_oEc) { l_strError = "Cannot write " + m_strPath + ": " + l_oEc.message(); return false; }
    m_jSaved = m_oBook.f_Json();
    return true;
}

void cActorFile::f_Set(const sActorDef& l_oDef) {
    const nlohmann::json l_jBefore = m_oBook.f_Json();
    m_oBook.f_Set(l_oDef);
    if (m_bEditing || m_oBook.f_Json() == l_jBefore) return;
    m_bEditing = true;
    m_vUndo.push_back(l_jBefore);
    if (m_vUndo.size() > g_nMaxUndo) m_vUndo.erase(m_vUndo.begin());
    m_vRedo.clear();
}

bool cActorFile::f_Undo() {
    if (m_vUndo.empty()) return false;
    m_vRedo.push_back(m_oBook.f_Json());
    const nlohmann::json l_jTo = m_vUndo.back();
    m_vUndo.pop_back();
    m_bEditing = false;
    return m_oBook.f_Load(l_jTo);
}

bool cActorFile::f_Redo() {
    if (m_vRedo.empty()) return false;
    m_vUndo.push_back(m_oBook.f_Json());
    const nlohmann::json l_jTo = m_vRedo.back();
    m_vRedo.pop_back();
    m_bEditing = false;
    return m_oBook.f_Load(l_jTo);
}

}  // namespace toms::next
