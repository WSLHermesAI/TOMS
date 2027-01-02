// cloud_text.h -- what the screens say about the cloud saves (docs/gameplay/59 §2): a row's state, and the question which of two saves
// that went on apart is used, their play times side by side (the owner, 2027-01-02).
#pragma once
#include <string>

namespace toms {

class cCloudSave;
class cLocale;
struct sCloudChoice;

struct sCloudQuestion { std::string m_strTitle, m_strBody, m_strYes, m_strNo; };   // yes: the cloud's save, or sign out

std::string f_CloudStatus(const cLocale& l_oL, const cCloudSave& l_oCloud);        // "": this game has no cloud saves
sCloudQuestion f_CloudQuestion(const cLocale& l_oL, const sCloudChoice* l_pChoice);   // none: sign out?

}  // namespace toms
