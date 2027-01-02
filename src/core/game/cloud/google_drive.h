// google_drive.h -- the game's hidden folder in the player's own Google Drive (docs/gameplay/59): the sign-in Google describes for
// installed apps (the browser, PKCE, an answer to this computer) and the folder's files. It asks only for drive.appdata: it cannot
// see the player's other files, and never their name or address. Blocking: for the cloud's own thread. No game, no disk.
#pragma once
#include "json_fwd.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace toms {

class cCloudPlatform;

enum class eCloudError { None, Network, SignedOut, Full, Refused, Cancelled };   // SignedOut: the account must be signed in again

struct sCloudFile {
    std::string m_strId, m_strName;
    std::string m_strPrint;        // of the save in it (cloud_pack.h)
    int m_iSaveVersion = 0;
};

struct sGoogleRules {
    std::string m_strClientId, m_strClientKey;   // the desktop client's "secret": Google asks for it and does not count it as one
    std::string m_strAuthUrl, m_strTokenUrl, m_strRevokeUrl, m_strDriveUrl;
    std::string m_strPageHtml;                   // what the browser shows once the player has agreed
};

class cGoogleDrive {
public:
    cGoogleDrive(cCloudPlatform& l_oPlatform, sGoogleRules l_oRules);

    eCloudError f_SignIn(int l_iMaxMs);   // the browser opens; until the player has answered there
    void f_SignOut();                     // Google is told to forget this sign-in; the files stay
    const std::string& f_Key() const { return m_strRefresh; }        // kept (sealed) for the next start
    void f_SetKey(const std::string& l_strKey) { m_strRefresh = l_strKey; m_strAccess.clear(); }

    eCloudError f_List(std::vector<sCloudFile>& l_vOut);             // the newest first
    eCloudError f_Get(const std::string& l_strId, std::string& l_strOut);
    eCloudError f_Put(const sCloudFile& l_oFile, const std::string& l_strContent);   // no m_strId: a new file

private:
    eCloudError f_Token(const std::string& l_strForm);               // both tokens from Google's answer
    eCloudError f_Call(const std::string& l_strMethod, const std::string& l_strPath, const std::string& l_strType, const std::string& l_strBody, std::string& l_strOut);

    cCloudPlatform& m_oPlatform;
    const sGoogleRules m_oRules;
    std::string m_strRefresh, m_strAccess;
    int64_t m_i64AccessEndS = 0;
};

std::string f_UrlText(const std::string& l_strText);                 // %XX for what a URL cannot hold
std::string f_UrlValue(const std::string& l_strUrl, const std::string& l_strName);   // "code" of "/?code=4%2Fx&state=y"

}  // namespace toms
