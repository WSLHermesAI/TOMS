// cloud_platform_win.cpp -- cloud_platform.h on Windows: WinHTTP, the default browser, a socket on 127.0.0.1, the user's own data
// protection (DPAPI). Every DLL of it is part of Windows.
#include "cloud_platform.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <wincrypt.h>
#include <winhttp.h>

#include <chrono>
#include <cstdio>
#include <mutex>

namespace toms {

namespace {

constexpr int g_iNetMs = 15000;                  // to reach the server, and for each part of its answer
constexpr int g_iSliceMs = 200;                  // a wait looks this often whether it was cancelled
constexpr size_t g_nMaxAsk = 16 * 1024;          // a browser's question
constexpr size_t g_nMaxAnswer = 32 * 1024 * 1024;

std::wstring f_Wide(const std::string& l_strText) {
    const int l_iN = MultiByteToWideChar(CP_UTF8, 0, l_strText.data(), (int)l_strText.size(), nullptr, 0);
    std::wstring l_strOut((size_t)l_iN, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, l_strText.data(), (int)l_strText.size(), l_strOut.data(), l_iN);
    return l_strOut;
}

class cCloudPlatformWin final : public cCloudPlatform {
public:
    cCloudPlatformWin() { WSADATA l_oData{}; m_bSockets = WSAStartup(MAKEWORD(2, 2), &l_oData) == 0; }
    ~cCloudPlatformWin() override {
        f_CloseListen();
        if (m_hSession) WinHttpCloseHandle(m_hSession);
        if (m_bSockets) WSACleanup();
    }

    sCloudAnswer f_Ask(const sCloudAsk& l_oAsk) override;
    bool f_OpenPage(const std::string& l_strUrl) override {
        return (INT_PTR)ShellExecuteW(nullptr, L"open", f_Wide(l_strUrl).c_str(), nullptr, nullptr, SW_SHOWNORMAL) > 32;   // (its "no error")
    }
    int f_Listen() override;
    std::string f_WaitPage(const std::string& l_strHas, const std::string& l_strHtml, int l_iMaxMs) override;
    std::string f_Random(size_t l_nBytes) override {
        std::string l_strOut(l_nBytes, '\0');
        return BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(l_strOut.data()), (ULONG)l_nBytes, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0 ? l_strOut : std::string();
    }
    std::string f_Seal(const std::string& l_strBytes) override { return f_Protect(l_strBytes, true); }
    std::string f_Unseal(const std::string& l_strBytes) override { return f_Protect(l_strBytes, false); }

    void f_Cancel() override {
        std::lock_guard<std::mutex> l_oL(m_oLock);
        m_bCancel = true;
        if (m_hRequest) { WinHttpCloseHandle(m_hRequest); m_hRequest = nullptr; }   // what waits on it ends with an error
    }
    void f_Resume() override { std::lock_guard<std::mutex> l_oL(m_oLock); m_bCancel = false; }

private:
    bool f_Cancelled() { std::lock_guard<std::mutex> l_oL(m_oLock); return m_bCancel; }
    void f_CloseRequest() { std::lock_guard<std::mutex> l_oL(m_oLock); if (m_hRequest) { WinHttpCloseHandle(m_hRequest); m_hRequest = nullptr; } }
    void f_CloseListen() { if (m_uListen != INVALID_SOCKET) closesocket(m_uListen); m_uListen = INVALID_SOCKET; }
    bool f_Ready(SOCKET l_uS, int l_iMs);   // something to read before the time is over
    static std::string f_Protect(const std::string& l_strBytes, bool l_bSeal);

    std::mutex m_oLock;
    HINTERNET m_hSession = nullptr, m_hRequest = nullptr;   // m_hRequest under m_oLock: f_Cancel closes it from the game's thread
    SOCKET m_uListen = INVALID_SOCKET;
    bool m_bSockets = false, m_bCancel = false;
};

sCloudAnswer cCloudPlatformWin::f_Ask(const sCloudAsk& l_oAsk) {
    sCloudAnswer l_oA;
    if (!m_hSession) {
        m_hSession = WinHttpOpen(L"TOMS", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!m_hSession) return l_oA;
        WinHttpSetTimeouts(m_hSession, g_iNetMs, g_iNetMs, g_iNetMs, g_iNetMs);
    }
    const std::wstring l_strUrl = f_Wide(l_oAsk.m_strUrl);
    URL_COMPONENTS l_oU{};
    l_oU.dwStructSize = sizeof l_oU;
    l_oU.dwHostNameLength = l_oU.dwUrlPathLength = l_oU.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(l_strUrl.c_str(), 0, 0, &l_oU)) return l_oA;
    const std::wstring l_strHost(l_oU.lpszHostName, l_oU.dwHostNameLength);
    const std::wstring l_strPath = std::wstring(l_oU.lpszUrlPath, l_oU.dwUrlPathLength) + std::wstring(l_oU.lpszExtraInfo, l_oU.dwExtraInfoLength);
    HINTERNET l_hConnect = WinHttpConnect(m_hSession, l_strHost.c_str(), l_oU.nPort, 0);
    if (!l_hConnect) return l_oA;
    HINTERNET l_hR = WinHttpOpenRequest(l_hConnect, f_Wide(l_oAsk.m_strMethod).c_str(), l_strPath.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                        WINHTTP_FLAG_ESCAPE_DISABLE | (l_oU.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0));
    bool l_bGo = l_hR != nullptr;
    if (l_bGo) {
        std::lock_guard<std::mutex> l_oL(m_oLock);
        if (m_bCancel) { WinHttpCloseHandle(l_hR); l_bGo = false; }
        else m_hRequest = l_hR;
    }
    if (l_bGo) {
        std::string l_strHeaders;
        for (const auto& [l_strName, l_strValue] : l_oAsk.m_vHeaders) l_strHeaders += l_strName + ": " + l_strValue + "\r\n";
        const std::wstring l_strWide = f_Wide(l_strHeaders);
        bool l_bOk = WinHttpSendRequest(l_hR, l_strWide.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : l_strWide.c_str(), (DWORD)l_strWide.size(),
                                        l_oAsk.m_strBody.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(l_oAsk.m_strBody.data()), (DWORD)l_oAsk.m_strBody.size(), (DWORD)l_oAsk.m_strBody.size(), 0) &&
                     WinHttpReceiveResponse(l_hR, nullptr);
        DWORD l_uStatus = 0, l_uSize = sizeof l_uStatus;
        l_bOk = l_bOk && WinHttpQueryHeaders(l_hR, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &l_uStatus, &l_uSize, WINHTTP_NO_HEADER_INDEX);
        char l_pszPart[8192];
        for (DWORD l_uGot = 1; l_bOk && l_uGot > 0;) {
            l_bOk = WinHttpReadData(l_hR, l_pszPart, sizeof l_pszPart, &l_uGot) && l_oA.m_strBody.size() < g_nMaxAnswer;
            if (l_bOk) l_oA.m_strBody.append(l_pszPart, l_uGot);
        }
        if (l_bOk) l_oA.m_iStatus = (int)l_uStatus;
        else { fprintf(stderr, "[cloud] no answer from the network (%lu)\n", GetLastError()); l_oA.m_strBody.clear(); }
        f_CloseRequest();
    }
    WinHttpCloseHandle(l_hConnect);
    return l_oA;
}

int cCloudPlatformWin::f_Listen() {
    f_CloseListen();
    if (!m_bSockets) return 0;
    m_uListen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in l_oAt{};
    l_oAt.sin_family = AF_INET;
    l_oAt.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // this computer only; the port: any free one
    int l_iSize = sizeof l_oAt;
    if (m_uListen == INVALID_SOCKET || bind(m_uListen, reinterpret_cast<sockaddr*>(&l_oAt), l_iSize) != 0 || listen(m_uListen, 4) != 0 ||
        getsockname(m_uListen, reinterpret_cast<sockaddr*>(&l_oAt), &l_iSize) != 0) { f_CloseListen(); return 0; }
    return ntohs(l_oAt.sin_port);
}

bool cCloudPlatformWin::f_Ready(SOCKET l_uS, int l_iMs) {
    for (int l_iWaited = 0; l_iWaited < l_iMs && !f_Cancelled(); l_iWaited += g_iSliceMs) {
        fd_set l_oSet;
        FD_ZERO(&l_oSet);
        FD_SET(l_uS, &l_oSet);
        timeval l_oT{0, g_iSliceMs * 1000};
        const int l_iN = select(0, &l_oSet, nullptr, nullptr, &l_oT);
        if (l_iN != 0) return l_iN > 0;
    }
    return false;
}

std::string cCloudPlatformWin::f_WaitPage(const std::string& l_strHas, const std::string& l_strHtml, int l_iMaxMs) {
    const auto l_oEnd = std::chrono::steady_clock::now() + std::chrono::milliseconds(l_iMaxMs);
    std::string l_strPage;
    while (l_strPage.empty() && m_uListen != INVALID_SOCKET) {
        const int l_iLeft = (int)std::chrono::duration_cast<std::chrono::milliseconds>(l_oEnd - std::chrono::steady_clock::now()).count();
        if (l_iLeft <= 0 || !f_Ready(m_uListen, l_iLeft)) break;
        const SOCKET l_uS = accept(m_uListen, nullptr, nullptr);
        if (l_uS == INVALID_SOCKET) continue;
        std::string l_strAsk;   // "GET /?state=...&code=... HTTP/1.1" and its headers
        char l_pszPart[2048];
        while (l_strAsk.find("\r\n\r\n") == std::string::npos && l_strAsk.size() < g_nMaxAsk && f_Ready(l_uS, 2000)) {
            const int l_iGot = recv(l_uS, l_pszPart, sizeof l_pszPart, 0);
            if (l_iGot <= 0) break;
            l_strAsk.append(l_pszPart, (size_t)l_iGot);
        }
        const size_t l_nFrom = l_strAsk.find(' '), l_nTo = l_nFrom == std::string::npos ? l_nFrom : l_strAsk.find(' ', l_nFrom + 1);
        const std::string l_strTarget = l_nTo == std::string::npos ? std::string() : l_strAsk.substr(l_nFrom + 1, l_nTo - l_nFrom - 1);
        const bool l_bIt = l_strAsk.rfind("GET ", 0) == 0 && l_strTarget.find(l_strHas) != std::string::npos;   // (a browser asks for its icon too)
        const std::string l_strAnswer = l_bIt ? "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\nConnection: close\r\nContent-Length: " + std::to_string(l_strHtml.size()) + "\r\n\r\n" + l_strHtml
                                              : std::string("HTTP/1.1 404 Not Found\r\nConnection: close\r\nContent-Length: 0\r\n\r\n");
        send(l_uS, l_strAnswer.data(), (int)l_strAnswer.size(), 0);
        shutdown(l_uS, SD_SEND);
        if (f_Ready(l_uS, 1000)) recv(l_uS, l_pszPart, sizeof l_pszPart, 0);   // the browser closes first, so it has read all of it
        closesocket(l_uS);
        if (l_bIt) l_strPage = l_strTarget;
    }
    f_CloseListen();
    return l_strPage;
}

std::string cCloudPlatformWin::f_Protect(const std::string& l_strBytes, bool l_bSeal) {
    DATA_BLOB l_oIn{(DWORD)l_strBytes.size(), reinterpret_cast<BYTE*>(const_cast<char*>(l_strBytes.data()))}, l_oOut{};
    const BOOL l_bOk = l_bSeal ? CryptProtectData(&l_oIn, L"TOMS", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &l_oOut)
                               : CryptUnprotectData(&l_oIn, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &l_oOut);
    if (!l_bOk) return {};
    std::string l_strOut(reinterpret_cast<char*>(l_oOut.pbData), l_oOut.cbData);
    SecureZeroMemory(l_oOut.pbData, l_oOut.cbData);
    LocalFree(l_oOut.pbData);
    return l_strOut;
}

}  // namespace

std::unique_ptr<cCloudPlatform> f_MakeCloudPlatform() { return std::make_unique<cCloudPlatformWin>(); }

}  // namespace toms

#else

namespace toms {
std::unique_ptr<cCloudPlatform> f_MakeCloudPlatform() { return nullptr; }   // (the web, Android: when the owner asks for them)
}  // namespace toms

#endif
