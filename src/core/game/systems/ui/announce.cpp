// announce.cpp -- see announce.h.
#include "announce.h"

#include "travel_state.h"   // sNotice

#include <algorithm>

void toms::f_Announce(std::vector<sNotice>& l_vNotices, const std::string& l_strTitle, const std::string& l_strLine) {
    if (l_strLine.empty()) return;
    if (!l_vNotices.empty() && l_vNotices.back().m_strTitle == l_strTitle) {
        std::string& l_strBody = l_vNotices.back().m_strBody;
        const size_t l_nLast = l_strBody.rfind('\n');
        if (l_strBody.compare(l_nLast == std::string::npos ? 0 : l_nLast + 1, std::string::npos, l_strLine) == 0) return;   // (the same words twice at once: once)
        if ((int)std::count(l_strBody.begin(), l_strBody.end(), '\n') + 1 < g_iAnnounceLines) {
            l_strBody += "\n" + l_strLine;
            return;
        }
    }
    l_vNotices.push_back({l_strTitle, l_strLine});
}
