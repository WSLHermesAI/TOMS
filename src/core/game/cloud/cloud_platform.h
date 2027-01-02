// cloud_platform.h -- what a sign-in and the Drive need of the computer: the network, the browser, a port for the browser's answer,
// random bytes, a place only this user can read (docs/gameplay/59 §3). Windows: cloud_platform_win.cpp; elsewhere none yet.
#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace toms {

struct sCloudAsk {
    std::string m_strMethod, m_strUrl, m_strBody;
    std::vector<std::pair<std::string, std::string>> m_vHeaders;
};
struct sCloudAnswer {
    int m_iStatus = 0;   // HTTP's; 0: no answer (no network, cancelled)
    std::string m_strBody;
};

class cCloudPlatform {   // called by the cloud's own thread, except f_Cancel and f_Resume
public:
    virtual ~cCloudPlatform() = default;
    virtual sCloudAnswer f_Ask(const sCloudAsk& l_oAsk) = 0;
    virtual bool f_OpenPage(const std::string& l_strUrl) = 0;
    virtual int f_Listen() = 0;   // a free port of this computer only, for one sign-in; 0: none
    // The first page the browser asks there with l_strHas in it ("/?state=...&code=..."), answered with l_strHtml; "": time over, cancelled
    virtual std::string f_WaitPage(const std::string& l_strHas, const std::string& l_strHtml, int l_iMaxMs) = 0;
    virtual std::string f_Random(size_t l_nBytes) = 0;
    virtual std::string f_Seal(const std::string& l_strBytes) = 0;     // only this user of this computer can open it again; "": failed
    virtual std::string f_Unseal(const std::string& l_strBytes) = 0;
    virtual void f_Cancel() = 0;   // what runs ends with no answer, and so does all asked until f_Resume
    virtual void f_Resume() = 0;
};

std::unique_ptr<cCloudPlatform> f_MakeCloudPlatform();   // none: this platform has no cloud saves

}  // namespace toms
