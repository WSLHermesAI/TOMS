// md5_test.cpp -- toms::f_Md5Hex (md5.h) against RFC 1321's test suite. Exits 0 on success.
#include "md5.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

int main() {
    struct sCase { const char* m_pszIn; const char* m_pszMd5; };
    const sCase l_arrCases[] = {   // RFC 1321 appendix A.5
        {"", "d41d8cd98f00b204e9800998ecf8427e"},
        {"a", "0cc175b9c0f1b6a831c399e269772661"},
        {"abc", "900150983cd24fb0d6963f7d28e17f72"},
        {"message digest", "f96b697d7cb7938d525a2f31aaf161d0"},
        {"abcdefghijklmnopqrstuvwxyz", "c3fcd3d76192e4007dfb496cca67e13b"},
        {"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789", "d174ab98d277d9f5a5611c2c9f419d9f"},
        {"12345678901234567890123456789012345678901234567890123456789012345678901234567890", "57edf4a22be3c955ac49da2e2107b67a"},
    };
    for (const sCase& l_oC : l_arrCases) {
        const std::string l_strGot = toms::f_Md5Hex(std::string(l_oC.m_pszIn));
        if (l_strGot != l_oC.m_pszMd5) std::printf("  md5(\"%s\") = %s, want %s\n", l_oC.m_pszIn, l_strGot.c_str(), l_oC.m_pszMd5);
        CHECK(l_strGot == l_oC.m_pszMd5, "RFC 1321 test value");
    }
    // the padding's edges: 55, 56, 63, 64 and 65 bytes (one block or two at the end)
    const char* const l_arrEdges[] = {"ef1772b6dff9a122358552954ad0df65", "3b0c8ac703f828b04c6c197006d17218",
                                      "b06521f39153d618550606be297466d5", "014842d480b571495a4a0363793f7367",
                                      "c743a45e0d2e6a95cb859adae0248435"};
    const int l_arrLens[] = {55, 56, 63, 64, 65};
    for (int l_iI = 0; l_iI < 5; l_iI++) {
        const std::string l_strGot = toms::f_Md5Hex(std::string((size_t)l_arrLens[l_iI], 'a'));
        if (l_strGot != l_arrEdges[l_iI]) std::printf("  md5(%d x 'a') = %s, want %s\n", l_arrLens[l_iI], l_strGot.c_str(), l_arrEdges[l_iI]);
        CHECK(l_strGot == l_arrEdges[l_iI], "a block's edge");
    }
    std::printf(g_iFail ? "md5_test: %d failed\n" : "md5_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
