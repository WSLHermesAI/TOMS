// run_progress.h -- an auto-play run's simple log (docs/gameplay/34 §6.6): the floor changes, the monsters cleared and how it
// stopped, nothing else. A hidden run shows no picture, so the run writes each line at once into progress.txt of its folder
// and the battle editor's Auto-play tab reads the new ones while it plays. A line: <game ms> TAB <kind> TAB <floor> TAB ...
//
// The pilot makes the steps (cAutoPilot::f_Progress); cRunProgressWriter is the game's, cRunProgressReader the editor's.
#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace toms {

enum class eAutoProgress { Floor, Clear, Stop };
struct sAutoProgress {
    eAutoProgress m_eKind = eAutoProgress::Floor;
    int m_iGameMs = 0;
    std::string m_strFloor;                    // "F03"
    std::string m_strText;                     // Clear: the monsters' ids ("bat+slime"); Stop: why
    int m_iLv = 0, m_iHp = 0, m_iMaxHp = 0;    // Floor: the hero on entering it
};

std::string f_ProgressToLine(const sAutoProgress& l_oP);
bool f_ProgressFromLine(const std::string& l_strLine, sAutoProgress& l_oP);   // false: not a line of it

class cRunProgressWriter {
public:
    void f_Open(const std::string& l_strRunDir);   // a new file; "": none is written
    void f_Follow(const std::vector<sAutoProgress>& l_vAll);   // the steps not written yet, on disk at once
    void f_Close();
private:
    std::ofstream m_oFile;
    size_t m_nWritten = 0;
};

class cRunProgressReader {
public:
    explicit cRunProgressReader(const std::string& l_strRunDir);
    std::vector<sAutoProgress> f_ReadNew();    // the whole lines written since the last call (none: no file yet)
private:
    std::filesystem::path m_oPath;
    std::streamoff m_llAt = 0;                 // read up to here
};

}  // namespace toms
