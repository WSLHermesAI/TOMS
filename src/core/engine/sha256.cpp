// sha256.cpp -- see sha256.h.
#include "sha256.h"

#include <array>
#include <cstdint>

namespace toms {

namespace {

constexpr uint32_t g_arrK[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
constexpr char g_pszDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

uint32_t f_Rotr(uint32_t l_uX, uint32_t l_uN) { return (l_uX >> l_uN) | (l_uX << (32 - l_uN)); }

void f_Block(std::array<uint32_t, 8>& l_arrH, const unsigned char* l_pBlock) {
    uint32_t l_arrW[64];
    for (size_t l_nI = 0; l_nI < 16; l_nI++)
        l_arrW[l_nI] = ((uint32_t)l_pBlock[l_nI * 4] << 24) | ((uint32_t)l_pBlock[l_nI * 4 + 1] << 16) | ((uint32_t)l_pBlock[l_nI * 4 + 2] << 8) | (uint32_t)l_pBlock[l_nI * 4 + 3];
    for (size_t l_nI = 16; l_nI < 64; l_nI++) {
        const uint32_t l_uA = l_arrW[l_nI - 15], l_uB = l_arrW[l_nI - 2];
        l_arrW[l_nI] = l_arrW[l_nI - 16] + (f_Rotr(l_uA, 7) ^ f_Rotr(l_uA, 18) ^ (l_uA >> 3)) + l_arrW[l_nI - 7] + (f_Rotr(l_uB, 17) ^ f_Rotr(l_uB, 19) ^ (l_uB >> 10));
    }
    std::array<uint32_t, 8> l_arrS = l_arrH;
    for (size_t l_nI = 0; l_nI < 64; l_nI++) {
        const uint32_t l_uE = l_arrS[4], l_uA = l_arrS[0];
        const uint32_t l_uT1 = l_arrS[7] + (f_Rotr(l_uE, 6) ^ f_Rotr(l_uE, 11) ^ f_Rotr(l_uE, 25)) + ((l_uE & l_arrS[5]) ^ (~l_uE & l_arrS[6])) + g_arrK[l_nI] + l_arrW[l_nI];
        const uint32_t l_uT2 = (f_Rotr(l_uA, 2) ^ f_Rotr(l_uA, 13) ^ f_Rotr(l_uA, 22)) + ((l_uA & l_arrS[1]) ^ (l_uA & l_arrS[2]) ^ (l_arrS[1] & l_arrS[2]));
        l_arrS = {l_uT1 + l_uT2, l_uA, l_arrS[1], l_arrS[2], l_arrS[3] + l_uT1, l_uE, l_arrS[5], l_arrS[6]};
    }
    for (size_t l_nI = 0; l_nI < 8; l_nI++) l_arrH[l_nI] += l_arrS[l_nI];
}

}  // namespace

std::string f_Sha256(const std::string& l_strBytes) {
    std::array<uint32_t, 8> l_arrH = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::string l_strAll = l_strBytes;
    l_strAll += (char)0x80;
    while (l_strAll.size() % 64 != 56) l_strAll += '\0';
    const uint64_t l_u64Bits = (uint64_t)l_strBytes.size() * 8;
    for (int l_iI = 7; l_iI >= 0; l_iI--) l_strAll += (char)((l_u64Bits >> (l_iI * 8)) & 0xff);
    for (size_t l_nAt = 0; l_nAt < l_strAll.size(); l_nAt += 64) f_Block(l_arrH, reinterpret_cast<const unsigned char*>(l_strAll.data()) + l_nAt);
    std::string l_strOut;
    for (const uint32_t l_uH : l_arrH) for (int l_iI = 3; l_iI >= 0; l_iI--) l_strOut += (char)((l_uH >> (l_iI * 8)) & 0xff);
    return l_strOut;
}

std::string f_Base64Url(const std::string& l_strBytes) {
    std::string l_strOut;
    uint32_t l_uBits = 0;
    int l_iHave = 0;
    for (const char l_cC : l_strBytes) {
        l_uBits = (l_uBits << 8) | (unsigned char)l_cC;
        for (l_iHave += 8; l_iHave >= 6; l_iHave -= 6) l_strOut += g_pszDigits[(l_uBits >> (l_iHave - 6)) & 63];
    }
    if (l_iHave > 0) l_strOut += g_pszDigits[(l_uBits << (6 - l_iHave)) & 63];
    return l_strOut;
}

bool f_FromBase64Url(const std::string& l_strText, std::string& l_strOut) {
    l_strOut.clear();
    const std::string l_strDigits = g_pszDigits;
    uint32_t l_uBits = 0;
    int l_iHave = 0;
    for (const char l_cC : l_strText) {
        const size_t l_nAt = l_strDigits.find(l_cC);
        if (l_nAt == std::string::npos) return false;
        l_uBits = (l_uBits << 6) | (uint32_t)l_nAt;
        l_iHave += 6;
        if (l_iHave >= 8) { l_iHave -= 8; l_strOut += (char)((l_uBits >> l_iHave) & 0xff); }
    }
    return l_strText.size() % 4 != 1;
}

}  // namespace toms
