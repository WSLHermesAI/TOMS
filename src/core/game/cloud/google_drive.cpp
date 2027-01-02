// google_drive.cpp -- see google_drive.h. https://developers.google.com/accounts/docs/OAuth2InstalledApp,
// https://developers.google.com/workspace/drive/api/reference/rest/v3/files
#include "google_drive.h"

#include "cloud_platform.h"
#include "names/cloud_names.h"
#include "sha256.h"

#include <json.hpp>

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <utility>

namespace toms {

namespace {

constexpr int g_iEarlyS = 60;   // a token is renewed this long before its end
constexpr const char g_pszFormType[] = "application/x-www-form-urlencoded";   // name-ok
constexpr const char g_pszBoundary[] = "toms_save_part";                      // name-ok

nlohmann::json f_Parse(const std::string& l_strText) { return nlohmann::json::parse(l_strText, nullptr, false); }
std::string f_TextOf(const nlohmann::json& l_jJ, const char* l_pszField) {
    if (!l_jJ.is_object()) return {};
    const auto l_it = l_jJ.find(l_pszField);
    return l_it != l_jJ.end() && l_it->is_string() ? l_it->get<std::string>() : std::string();
}

}  // namespace

std::string f_UrlText(const std::string& l_strText) {
    std::string l_strOut;
    char l_pszB[4];
    for (const char l_cC : l_strText) {
        const bool l_bPlain = (l_cC >= 'a' && l_cC <= 'z') || (l_cC >= 'A' && l_cC <= 'Z') || (l_cC >= '0' && l_cC <= '9') || l_cC == '-' || l_cC == '_' || l_cC == '.' || l_cC == '~';
        if (l_bPlain) { l_strOut += l_cC; continue; }
        std::snprintf(l_pszB, sizeof l_pszB, "%%%02X", (unsigned char)l_cC);
        l_strOut += l_pszB;
    }
    return l_strOut;
}

std::string f_UrlValue(const std::string& l_strUrl, const std::string& l_strName) {
    size_t l_nAt = l_strUrl.find('?');
    while (l_nAt != std::string::npos) {
        const size_t l_nEnd = l_strUrl.find('&', l_nAt + 1);
        const std::string l_strPair = l_strUrl.substr(l_nAt + 1, l_nEnd == std::string::npos ? std::string::npos : l_nEnd - l_nAt - 1);
        if (l_strPair.rfind(l_strName + "=", 0) == 0) {
            std::string l_strOut;
            for (size_t l_nI = l_strName.size() + 1; l_nI < l_strPair.size(); l_nI++) {
                if (l_strPair[l_nI] == '%' && l_nI + 2 < l_strPair.size()) { l_strOut += (char)std::strtol(l_strPair.substr(l_nI + 1, 2).c_str(), nullptr, 16); l_nI += 2; }
                else l_strOut += l_strPair[l_nI] == '+' ? ' ' : l_strPair[l_nI];
            }
            return l_strOut;
        }
        l_nAt = l_nEnd;
    }
    return {};
}

cGoogleDrive::cGoogleDrive(cCloudPlatform& l_oPlatform, sGoogleRules l_oRules) : m_oPlatform(l_oPlatform), m_oRules(std::move(l_oRules)) {}

eCloudError cGoogleDrive::f_Token(const std::string& l_strForm) {
    std::string l_strBody = "client_id=" + f_UrlText(m_oRules.m_strClientId) + "&" + l_strForm;   // name-ok
    if (!m_oRules.m_strClientKey.empty()) l_strBody += "&client_secret=" + f_UrlText(m_oRules.m_strClientKey);   // name-ok
    const sCloudAnswer l_oA = m_oPlatform.f_Ask({"POST", m_oRules.m_strTokenUrl, l_strBody, {{"Content-Type", g_pszFormType}}});   // name-ok
    if (l_oA.m_iStatus == 0 || l_oA.m_iStatus >= 500) return eCloudError::Network;
    const nlohmann::json l_jA = f_Parse(l_oA.m_strBody);
    const std::string l_strAccess = f_TextOf(l_jA, google::g_pszAccessToken);
    if (l_oA.m_iStatus != 200 || l_strAccess.empty()) {
        const std::string l_strWhy = f_TextOf(l_jA, google::g_pszError);
        fprintf(stderr, "[cloud] Google gave no token: %d %s\n", l_oA.m_iStatus, l_strWhy.c_str());
        return l_strWhy == google::g_pszInvalidGrant ? eCloudError::SignedOut : eCloudError::Refused;
    }
    m_strAccess = l_strAccess;
    const auto l_itEnd = l_jA.find(google::g_pszExpiresIn);
    m_i64AccessEndS = (int64_t)std::time(nullptr) + (l_itEnd != l_jA.end() && l_itEnd->is_number() ? l_itEnd->get<int64_t>() : 3600) - g_iEarlyS;
    if (const std::string l_strRefresh = f_TextOf(l_jA, google::g_pszRefreshToken); !l_strRefresh.empty()) m_strRefresh = l_strRefresh;
    return eCloudError::None;
}

eCloudError cGoogleDrive::f_SignIn(int l_iMaxMs) {
    const int l_iPort = m_oPlatform.f_Listen();
    const std::string l_strVerifier = f_Base64Url(m_oPlatform.f_Random(48)), l_strState = f_Base64Url(m_oPlatform.f_Random(24));
    if (l_iPort == 0 || l_strVerifier.size() < 43 || l_strState.size() < 16) return eCloudError::Refused;
    const std::string l_strBack = "http://127.0.0.1:" + std::to_string(l_iPort);   // name-ok
    const std::string l_strUrl = m_oRules.m_strAuthUrl + "?response_type=code&code_challenge_method=S256&access_type=offline&prompt=consent&client_id=" +   // name-ok
                                 f_UrlText(m_oRules.m_strClientId) + "&redirect_uri=" + f_UrlText(l_strBack) + "&scope=" + f_UrlText(google::g_pszScope) +   // name-ok
                                 "&code_challenge=" + f_Base64Url(f_Sha256(l_strVerifier)) + "&state=" + l_strState;   // name-ok
    if (!m_oPlatform.f_OpenPage(l_strUrl)) return eCloudError::Refused;
    // only the answer with this sign-in's own state counts: another program's page on this computer does not
    const std::string l_strPage = m_oPlatform.f_WaitPage(std::string(google::g_pszState) + "=" + l_strState, m_oRules.m_strPageHtml, l_iMaxMs);
    const std::string l_strCode = f_UrlValue(l_strPage, google::g_pszCode);
    if (l_strPage.empty() || f_UrlValue(l_strPage, google::g_pszState) != l_strState || l_strCode.empty()) return eCloudError::Cancelled;   // (not agreed: "error=access_denied")
    m_strRefresh.clear();
    const eCloudError l_eE = f_Token("grant_type=authorization_code&code=" + f_UrlText(l_strCode) + "&code_verifier=" + l_strVerifier + "&redirect_uri=" + f_UrlText(l_strBack));   // name-ok
    if (l_eE != eCloudError::None) return l_eE == eCloudError::SignedOut ? eCloudError::Refused : l_eE;
    return m_strRefresh.empty() ? eCloudError::Refused : eCloudError::None;
}

void cGoogleDrive::f_SignOut() {
    if (!m_strRefresh.empty()) m_oPlatform.f_Ask({"POST", m_oRules.m_strRevokeUrl, "token=" + f_UrlText(m_strRefresh), {{"Content-Type", g_pszFormType}}});   // name-ok
    m_strRefresh.clear();
    m_strAccess.clear();
}

eCloudError cGoogleDrive::f_Call(const std::string& l_strMethod, const std::string& l_strPath, const std::string& l_strType, const std::string& l_strBody, std::string& l_strOut) {
    if (m_strRefresh.empty()) return eCloudError::SignedOut;
    for (int l_iTry = 0; l_iTry < 2; l_iTry++) {
        if (m_strAccess.empty() || (int64_t)std::time(nullptr) >= m_i64AccessEndS)
            if (const eCloudError l_eE = f_Token("grant_type=refresh_token&refresh_token=" + f_UrlText(m_strRefresh)); l_eE != eCloudError::None) return l_eE;   // name-ok
        sCloudAsk l_oAsk{l_strMethod, m_oRules.m_strDriveUrl + l_strPath, l_strBody, {{"Authorization", "Bearer " + m_strAccess}}};   // name-ok
        if (!l_strType.empty()) l_oAsk.m_vHeaders.push_back({"Content-Type", l_strType});   // name-ok
        const sCloudAnswer l_oA = m_oPlatform.f_Ask(l_oAsk);
        if (l_oA.m_iStatus >= 200 && l_oA.m_iStatus < 300) { l_strOut = l_oA.m_strBody; return eCloudError::None; }
        if (l_oA.m_iStatus == 0) return eCloudError::Network;
        if (l_oA.m_iStatus == 401) { m_strAccess.clear(); continue; }   // the token ended early: once more with a new one
        fprintf(stderr, "[cloud] Drive answered %d\n", l_oA.m_iStatus);
        if (l_oA.m_iStatus == 403 && l_oA.m_strBody.find(google::g_pszQuota) != std::string::npos) return eCloudError::Full;
        return l_oA.m_iStatus == 403 || l_oA.m_iStatus == 429 || l_oA.m_iStatus >= 500 ? eCloudError::Network : eCloudError::Refused;   // too much asked at once, or Google's own trouble: later
    }
    return eCloudError::SignedOut;
}

eCloudError cGoogleDrive::f_List(std::vector<sCloudFile>& l_vOut) {
    l_vOut.clear();
    std::string l_strNext;
    do {
        std::string l_strBody;
        const std::string l_strPage = l_strNext.empty() ? std::string() : "&pageToken=" + f_UrlText(l_strNext);   // name-ok
        if (const eCloudError l_eE = f_Call("GET", "/drive/v3/files?spaces=appDataFolder&orderBy=modifiedTime%20desc&pageSize=100&fields=nextPageToken%2Cfiles(id%2Cname%2CappProperties)" + l_strPage, "", "", l_strBody);   // name-ok
            l_eE != eCloudError::None) return l_eE;
        const nlohmann::json l_jA = f_Parse(l_strBody);
        if (!l_jA.is_object() || !l_jA.contains(google::g_pszFiles) || !l_jA[google::g_pszFiles].is_array()) return eCloudError::Network;   // (a wifi's own sign-in page)
        for (const nlohmann::json& l_jF : l_jA[google::g_pszFiles]) {
            const nlohmann::json l_jP = l_jF.is_object() ? l_jF.value(google::g_pszProps, nlohmann::json::object()) : nlohmann::json::object();
            l_vOut.push_back({f_TextOf(l_jF, google::g_pszId), f_TextOf(l_jF, google::g_pszName), f_TextOf(l_jP, google::g_pszPropPrint), std::atoi(f_TextOf(l_jP, google::g_pszPropVersion).c_str())});
        }
        l_strNext = f_TextOf(l_jA, google::g_pszNextPage);
    } while (!l_strNext.empty());
    return eCloudError::None;
}

eCloudError cGoogleDrive::f_Get(const std::string& l_strId, std::string& l_strOut) {
    return f_Call("GET", "/drive/v3/files/" + f_UrlText(l_strId) + "?alt=media", "", "", l_strOut);   // name-ok
}

// What the file holds and its print in one request, so the two are never of different saves
eCloudError cGoogleDrive::f_Put(const sCloudFile& l_oFile, const std::string& l_strContent) {
    nlohmann::json l_jMeta;
    l_jMeta[google::g_pszProps] = {{google::g_pszPropPrint, l_oFile.m_strPrint}, {google::g_pszPropVersion, std::to_string(l_oFile.m_iSaveVersion)}};
    if (l_oFile.m_strId.empty()) {
        l_jMeta[google::g_pszName] = l_oFile.m_strName;
        l_jMeta[google::g_pszParents] = nlohmann::json::array({google::g_pszFolder});
    }
    const std::string l_strPart = std::string("--") + g_pszBoundary + "\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n";   // name-ok
    const std::string l_strBody = l_strPart + l_jMeta.dump() + "\r\n" + l_strPart + l_strContent + "\r\n--" + g_pszBoundary + "--\r\n";
    const std::string l_strPath = "/upload/drive/v3/files" + (l_oFile.m_strId.empty() ? std::string() : "/" + f_UrlText(l_oFile.m_strId)) + "?uploadType=multipart&fields=id";   // name-ok
    std::string l_strOut;
    return f_Call(l_oFile.m_strId.empty() ? "POST" : "PATCH", l_strPath, std::string("multipart/related; boundary=") + g_pszBoundary, l_strBody, l_strOut);   // name-ok
}

}  // namespace toms
