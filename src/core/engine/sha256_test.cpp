// sha256_test.cpp -- sha256.h against FIPS 180-4's examples, RFC 7636's sign-in example and RFC 4648's base64. Exits 0 on success.
#include "sha256.h"

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", msg); g_iFail++; } } while (0)

static std::string f_Hex(const std::string& l_strBytes) {
    std::string l_strOut;
    char l_pszB[3];
    for (const char l_cC : l_strBytes) { std::snprintf(l_pszB, sizeof l_pszB, "%02x", (unsigned char)l_cC); l_strOut += l_pszB; }
    return l_strOut;
}

int main() {
    CHECK(f_Hex(toms::f_Sha256("")) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "nothing");
    CHECK(f_Hex(toms::f_Sha256("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "one block");
    CHECK(f_Hex(toms::f_Sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")) == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", "two blocks");
    CHECK(f_Hex(toms::f_Sha256(std::string(1000000, 'a'))) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0", "a million bytes");
    CHECK(toms::f_Base64Url(toms::f_Sha256("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk")) == "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM", "RFC 7636: a verifier's challenge");
    CHECK(toms::f_Base64Url("fo") == "Zm8" && toms::f_Base64Url("foo") == "Zm9v" && toms::f_Base64Url("\xfb\xff") == "-_8", "base64url");
    std::string l_strAll, l_strBack;
    for (int l_iI = 0; l_iI < 256; l_iI++) l_strAll += (char)l_iI;
    CHECK(toms::f_FromBase64Url(toms::f_Base64Url(l_strAll), l_strBack) && l_strBack == l_strAll, "and back");
    CHECK(!toms::f_FromBase64Url("a+b", l_strBack) && !toms::f_FromBase64Url("abcde", l_strBack), "what is not base64url is refused");
    std::printf(g_iFail ? "sha256_test: %d failed\n" : "sha256_test: ok\n", g_iFail);
    return g_iFail ? 1 : 0;
}
