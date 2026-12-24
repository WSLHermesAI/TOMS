// run_record.cpp -- auto-play's play record in SQLite (run_record.h; docs/gameplay/34 §6)
#include "run_record.h"
#include "field_keys.h"   // toms::field
#include <sqlite3.h>
#include <cstdio>
#include <filesystem>

namespace toms {

namespace {
const char* g_pszSchema =
    "CREATE TABLE run (key TEXT PRIMARY KEY, value TEXT);"
    "CREATE TABLE inputs (upd INTEGER, ms INTEGER, kind INTEGER, dx INTEGER, dy INTEGER, arg INTEGER, ok INTEGER, item TEXT);"
    "CREATE TABLE events (upd INTEGER, ms INTEGER, kind TEXT, floor TEXT, x INTEGER, y INTEGER, a INTEGER, b INTEGER, text TEXT);"
    "CREATE TABLE snapshots (upd INTEGER, ms INTEGER, floor TEXT, state TEXT);"
    "CREATE TABLE summary (floor INTEGER, data TEXT);"
    "CREATE TABLE states (upd INTEGER, ms INTEGER, floor TEXT, state TEXT);";

std::string f_Text(sqlite3_stmt* l_pS, int l_iCol) {
    const unsigned char* l_pT = sqlite3_column_text(l_pS, l_iCol);
    return l_pT ? std::string(reinterpret_cast<const char*>(l_pT)) : std::string();
}
}  // namespace

cRunRecord::~cRunRecord() { f_Close(); }

bool cRunRecord::f_Exec(const char* l_pszSql) {
    char* l_pszErr = nullptr;
    if (sqlite3_exec(m_pDb, l_pszSql, nullptr, nullptr, &l_pszErr) == SQLITE_OK) return true;
    std::fprintf(stderr, "[record] %s\n", l_pszErr ? l_pszErr : "sqlite error");
    sqlite3_free(l_pszErr);
    return false;
}

void cRunRecord::f_Begin() { f_Exec("BEGIN"); }

bool cRunRecord::f_Create(const std::string& l_strPath, const nlohmann::json& l_jRun, std::string& l_strErr) {
    f_Close();
    std::error_code l_oEc;
    std::filesystem::remove(std::filesystem::u8path(l_strPath), l_oEc);
    if (sqlite3_open(l_strPath.c_str(), &m_pDb) != SQLITE_OK) {
        l_strErr = std::string("cannot make the record: ") + (m_pDb ? sqlite3_errmsg(m_pDb) : "out of memory");
        f_Close();
        return false;
    }
    f_Exec("PRAGMA journal_mode=OFF; PRAGMA synchronous=OFF;");   // a run's own file: speed first (a crash keeps what was committed)
    if (!f_Exec(g_pszSchema)) { l_strErr = "cannot make the record's tables"; f_Close(); return false; }
    sqlite3_prepare_v2(m_pDb, "INSERT INTO inputs VALUES (?,?,?,?,?,?,?,?)", -1, &m_pInput, nullptr);
    sqlite3_prepare_v2(m_pDb, "INSERT INTO events VALUES (?,?,?,?,?,?,?,?,?)", -1, &m_pEvent, nullptr);
    sqlite3_prepare_v2(m_pDb, "INSERT INTO snapshots VALUES (?,?,?,?)", -1, &m_pSnap, nullptr);
    sqlite3_prepare_v2(m_pDb, "INSERT INTO states VALUES (?,?,?,?)", -1, &m_pState, nullptr);
    m_bWriting = true;
    m_jRun = nlohmann::json::object();
    f_Begin();
    f_SetRun(field::g_pszFormat, g_iFormat);
    if (l_jRun.is_object())
        for (auto l_it = l_jRun.begin(); l_it != l_jRun.end(); ++l_it) f_SetRun(l_it.key(), l_it.value());
    return true;
}

void cRunRecord::f_SetRun(const std::string& l_strKey, const nlohmann::json& l_jValue) {
    m_jRun[l_strKey] = l_jValue;
    if (!f_Writing()) return;
    sqlite3_stmt* l_pS = nullptr;
    sqlite3_prepare_v2(m_pDb, "INSERT OR REPLACE INTO run VALUES (?,?)", -1, &l_pS, nullptr);
    const std::string l_strV = l_jValue.dump();
    sqlite3_bind_text(l_pS, 1, l_strKey.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(l_pS, 2, l_strV.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(l_pS);
    sqlite3_finalize(l_pS);
}

void cRunRecord::f_Input(int l_iUpdate, int l_iGameMs, const sAutoCmd& l_oC) {
    if (!f_Writing() || !m_pInput) return;
    sqlite3_reset(m_pInput);
    sqlite3_bind_int(m_pInput, 1, l_iUpdate);
    sqlite3_bind_int(m_pInput, 2, l_iGameMs);
    sqlite3_bind_int(m_pInput, 3, (int)l_oC.m_eKind);
    sqlite3_bind_int(m_pInput, 4, l_oC.m_eKind == eAutoCmd::Command ? (int)l_oC.m_eDo : l_oC.m_iDx);
    sqlite3_bind_int(m_pInput, 5, l_oC.m_iDy);
    sqlite3_bind_int(m_pInput, 6, l_oC.m_iArg);
    sqlite3_bind_int(m_pInput, 7, l_oC.m_bOk ? 1 : 0);
    sqlite3_bind_text(m_pInput, 8, l_oC.m_strItem.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(m_pInput);
}

void cRunRecord::f_Event(const sRecEvent& l_oE) {
    if (!f_Writing() || !m_pEvent) return;
    sqlite3_reset(m_pEvent);
    sqlite3_bind_int(m_pEvent, 1, l_oE.m_iUpdate);
    sqlite3_bind_int(m_pEvent, 2, l_oE.m_iGameMs);
    sqlite3_bind_text(m_pEvent, 3, l_oE.m_strKind.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(m_pEvent, 4, l_oE.m_strFloor.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(m_pEvent, 5, l_oE.m_iX);
    sqlite3_bind_int(m_pEvent, 6, l_oE.m_iY);
    sqlite3_bind_int(m_pEvent, 7, l_oE.m_iA);
    sqlite3_bind_int(m_pEvent, 8, l_oE.m_iB);
    sqlite3_bind_text(m_pEvent, 9, l_oE.m_strText.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(m_pEvent);
}

void cRunRecord::f_Snapshot(int l_iUpdate, int l_iGameMs, const std::string& l_strFloor, const nlohmann::json& l_jState) {
    if (!f_Writing() || !m_pSnap) return;
    const std::string l_strS = l_jState.dump();
    sqlite3_reset(m_pSnap);
    sqlite3_bind_int(m_pSnap, 1, l_iUpdate);
    sqlite3_bind_int(m_pSnap, 2, l_iGameMs);
    sqlite3_bind_text(m_pSnap, 3, l_strFloor.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(m_pSnap, 4, l_strS.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(m_pSnap);
}

void cRunRecord::f_State(const sRecState& l_oS) {
    if (!f_Writing() || !m_pState) return;
    const std::string l_strS = l_oS.m_jState.dump();
    sqlite3_reset(m_pState);
    sqlite3_bind_int(m_pState, 1, l_oS.m_iUpdate);
    sqlite3_bind_int(m_pState, 2, l_oS.m_iGameMs);
    sqlite3_bind_text(m_pState, 3, l_oS.m_strFloor.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(m_pState, 4, l_strS.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(m_pState);
}

void cRunRecord::f_Summary(const nlohmann::json& l_jFloors) {
    if (!f_Writing() || !l_jFloors.is_array()) return;
    f_Exec("DELETE FROM summary");
    sqlite3_stmt* l_pS = nullptr;
    sqlite3_prepare_v2(m_pDb, "INSERT INTO summary VALUES (?,?)", -1, &l_pS, nullptr);
    int l_iN = 0;
    for (const nlohmann::json& l_jF : l_jFloors) {
        const std::string l_strD = l_jF.dump();
        sqlite3_reset(l_pS);
        sqlite3_bind_int(l_pS, 1, l_iN++);
        sqlite3_bind_text(l_pS, 2, l_strD.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(l_pS);
    }
    sqlite3_finalize(l_pS);
}

void cRunRecord::f_Flush() {
    if (!f_Writing()) return;
    f_Exec("COMMIT");
    f_Begin();
}

void cRunRecord::f_Close() {
    if (!m_pDb) return;
    if (m_bWriting) f_Exec("COMMIT");
    for (sqlite3_stmt* l_pS : {m_pInput, m_pEvent, m_pSnap, m_pState}) if (l_pS) sqlite3_finalize(l_pS);
    m_pInput = m_pEvent = m_pSnap = m_pState = nullptr;
    sqlite3_close(m_pDb);
    m_pDb = nullptr;
    m_bWriting = false;
}

bool cRunRecord::f_Open(const std::string& l_strPath, std::string& l_strErr) {
    f_Close();
    if (!std::filesystem::exists(std::filesystem::u8path(l_strPath))) { l_strErr = "no record at " + l_strPath; return false; }
    if (sqlite3_open_v2(l_strPath.c_str(), &m_pDb, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
        l_strErr = std::string("cannot open the record: ") + (m_pDb ? sqlite3_errmsg(m_pDb) : "out of memory");
        f_Close();
        return false;
    }
    m_jRun = nlohmann::json::object();
    sqlite3_stmt* l_pS = nullptr;
    if (sqlite3_prepare_v2(m_pDb, "SELECT key, value FROM run", -1, &l_pS, nullptr) != SQLITE_OK) {
        l_strErr = "not an auto-play record (no run table)";
        f_Close();
        return false;
    }
    while (sqlite3_step(l_pS) == SQLITE_ROW) {
        const std::string l_strK = f_Text(l_pS, 0), l_strV = f_Text(l_pS, 1);
        m_jRun[l_strK] = nlohmann::json::parse(l_strV, nullptr, false);
    }
    sqlite3_finalize(l_pS);
    const int l_iFormat = m_jRun.value(field::g_pszFormat, 0);
    if (l_iFormat != g_iFormat) {
        l_strErr = "the record's format is " + std::to_string(l_iFormat) + ", this game reads " + std::to_string(g_iFormat);
        f_Close();
        return false;
    }
    return true;
}

std::vector<sRecInput> cRunRecord::f_Inputs() const {
    std::vector<sRecInput> l_vOut;
    sqlite3_stmt* l_pS = nullptr;
    if (!m_pDb || sqlite3_prepare_v2(m_pDb, "SELECT upd, ms, kind, dx, dy, arg, ok, item FROM inputs ORDER BY rowid", -1, &l_pS, nullptr) != SQLITE_OK) return l_vOut;
    while (sqlite3_step(l_pS) == SQLITE_ROW) {
        sRecInput l_oI;
        l_oI.m_iUpdate = sqlite3_column_int(l_pS, 0);
        l_oI.m_iGameMs = sqlite3_column_int(l_pS, 1);
        l_oI.m_oCmd.m_eKind = (eAutoCmd)sqlite3_column_int(l_pS, 2);
        if (l_oI.m_oCmd.m_eKind == eAutoCmd::Command) l_oI.m_oCmd.m_eDo = (eAutoBattleDo)sqlite3_column_int(l_pS, 3);
        else l_oI.m_oCmd.m_iDx = sqlite3_column_int(l_pS, 3);
        l_oI.m_oCmd.m_iDy = sqlite3_column_int(l_pS, 4);
        l_oI.m_oCmd.m_iArg = sqlite3_column_int(l_pS, 5);
        l_oI.m_oCmd.m_bOk = sqlite3_column_int(l_pS, 6) != 0;
        l_oI.m_oCmd.m_strItem = f_Text(l_pS, 7);
        l_vOut.push_back(std::move(l_oI));
    }
    sqlite3_finalize(l_pS);
    return l_vOut;
}

std::vector<sRecEvent> cRunRecord::f_Events() const {
    std::vector<sRecEvent> l_vOut;
    sqlite3_stmt* l_pS = nullptr;
    if (!m_pDb || sqlite3_prepare_v2(m_pDb, "SELECT upd, ms, kind, floor, x, y, a, b, text FROM events ORDER BY rowid", -1, &l_pS, nullptr) != SQLITE_OK) return l_vOut;
    while (sqlite3_step(l_pS) == SQLITE_ROW) {
        sRecEvent l_oE;
        l_oE.m_iUpdate = sqlite3_column_int(l_pS, 0);
        l_oE.m_iGameMs = sqlite3_column_int(l_pS, 1);
        l_oE.m_strKind = f_Text(l_pS, 2);
        l_oE.m_strFloor = f_Text(l_pS, 3);
        l_oE.m_iX = sqlite3_column_int(l_pS, 4);
        l_oE.m_iY = sqlite3_column_int(l_pS, 5);
        l_oE.m_iA = sqlite3_column_int(l_pS, 6);
        l_oE.m_iB = sqlite3_column_int(l_pS, 7);
        l_oE.m_strText = f_Text(l_pS, 8);
        l_vOut.push_back(std::move(l_oE));
    }
    sqlite3_finalize(l_pS);
    return l_vOut;
}

std::vector<sRecSnapshot> cRunRecord::f_Snapshots() const {
    std::vector<sRecSnapshot> l_vOut;
    sqlite3_stmt* l_pS = nullptr;
    if (!m_pDb || sqlite3_prepare_v2(m_pDb, "SELECT upd, ms, floor, state FROM snapshots ORDER BY rowid", -1, &l_pS, nullptr) != SQLITE_OK) return l_vOut;
    while (sqlite3_step(l_pS) == SQLITE_ROW) {
        sRecSnapshot l_oS;
        l_oS.m_iUpdate = sqlite3_column_int(l_pS, 0);
        l_oS.m_iGameMs = sqlite3_column_int(l_pS, 1);
        l_oS.m_strFloor = f_Text(l_pS, 2);
        l_oS.m_jState = nlohmann::json::parse(f_Text(l_pS, 3), nullptr, false);
        l_vOut.push_back(std::move(l_oS));
    }
    sqlite3_finalize(l_pS);
    return l_vOut;
}

std::vector<sRecState> cRunRecord::f_States() const {
    std::vector<sRecState> l_vOut;
    sqlite3_stmt* l_pS = nullptr;
    if (!m_pDb || sqlite3_prepare_v2(m_pDb, "SELECT upd, ms, floor, state FROM states ORDER BY upd", -1, &l_pS, nullptr) != SQLITE_OK) return l_vOut;
    while (sqlite3_step(l_pS) == SQLITE_ROW) {
        sRecState l_oS;
        l_oS.m_iUpdate = sqlite3_column_int(l_pS, 0);
        l_oS.m_iGameMs = sqlite3_column_int(l_pS, 1);
        l_oS.m_strFloor = f_Text(l_pS, 2);
        l_oS.m_jState = nlohmann::json::parse(f_Text(l_pS, 3), nullptr, false);
        if (l_oS.m_jState.is_object()) l_vOut.push_back(std::move(l_oS));
    }
    sqlite3_finalize(l_pS);
    return l_vOut;
}

nlohmann::json cRunRecord::f_SummaryJson() const {
    nlohmann::json l_jOut = nlohmann::json::array();
    sqlite3_stmt* l_pS = nullptr;
    if (!m_pDb || sqlite3_prepare_v2(m_pDb, "SELECT data FROM summary ORDER BY floor", -1, &l_pS, nullptr) != SQLITE_OK) return l_jOut;
    while (sqlite3_step(l_pS) == SQLITE_ROW) l_jOut.push_back(nlohmann::json::parse(f_Text(l_pS, 0), nullptr, false));
    sqlite3_finalize(l_pS);
    return l_jOut;
}

std::string cRunRecord::f_CmdName(eAutoCmd l_eK) {
    switch (l_eK) {
        case eAutoCmd::None: return "none";       // name-ok (log text)
        case eAutoCmd::Step: return "step";        // name-ok (the record's command name)
        case eAutoCmd::Confirm: return "enter";
        case eAutoCmd::Cancel: return "esc";
        case eAutoCmd::Choose: return "choose";   // name-ok (log text)
        case eAutoCmd::UseItem: return "item";    // name-ok (log text)
        case eAutoCmd::Attack: return "attack";   // name-ok (log text)
        case eAutoCmd::Answer: return "answer";
        case eAutoCmd::Guard: return "guard";     // name-ok (log text)
        case eAutoCmd::MoveCell: return "cell";
        case eAutoCmd::SkillPlay: return "play";  // name-ok (log text)
        case eAutoCmd::Command: return "command"; // name-ok (log text)
    }
    return "?";
}

}  // namespace toms
