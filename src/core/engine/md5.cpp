// md5.cpp -- RFC 1321, written from the specification (no third-party code).
#include "md5.h"

#include <cstdint>
#include <cstring>

namespace toms {

namespace {

constexpr uint32_t g_arrK[64] = {
    0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
    0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
    0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
    0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
    0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
    0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
    0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
    0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
constexpr uint32_t g_arrShift[64] = {7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
                                     5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
                                     4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
                                     6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};

inline uint32_t f_Rotl(uint32_t l_uX, uint32_t l_uN) { return (l_uX << l_uN) | (l_uX >> (32 - l_uN)); }

void f_Block(uint32_t l_arrH[4], const unsigned char* l_pBlock) {
    uint32_t l_arrM[16];
    for (int l_iI = 0; l_iI < 16; l_iI++)
        l_arrM[l_iI] = (uint32_t)l_pBlock[l_iI * 4] | ((uint32_t)l_pBlock[l_iI * 4 + 1] << 8) |
                       ((uint32_t)l_pBlock[l_iI * 4 + 2] << 16) | ((uint32_t)l_pBlock[l_iI * 4 + 3] << 24);
    uint32_t l_uA = l_arrH[0], l_uB = l_arrH[1], l_uC = l_arrH[2], l_uD = l_arrH[3];
    for (uint32_t l_uI = 0; l_uI < 64; l_uI++) {
        uint32_t l_uF, l_uG;
        if (l_uI < 16)      { l_uF = (l_uB & l_uC) | (~l_uB & l_uD); l_uG = l_uI; }
        else if (l_uI < 32) { l_uF = (l_uD & l_uB) | (~l_uD & l_uC); l_uG = (5 * l_uI + 1) % 16; }
        else if (l_uI < 48) { l_uF = l_uB ^ l_uC ^ l_uD;             l_uG = (3 * l_uI + 5) % 16; }
        else                { l_uF = l_uC ^ (l_uB | ~l_uD);          l_uG = (7 * l_uI) % 16; }
        const uint32_t l_uTmp = l_uD;
        l_uD = l_uC;
        l_uC = l_uB;
        l_uB = l_uB + f_Rotl(l_uA + l_uF + g_arrK[l_uI] + l_arrM[l_uG], g_arrShift[l_uI]);
        l_uA = l_uTmp;
    }
    l_arrH[0] += l_uA; l_arrH[1] += l_uB; l_arrH[2] += l_uC; l_arrH[3] += l_uD;
}

}  // namespace

std::string f_Md5Hex(const void* l_pData, size_t l_nBytes) {
    uint32_t l_arrH[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
    const unsigned char* l_pP = (const unsigned char*)l_pData;
    size_t l_nLeft = l_nBytes;
    while (l_nLeft >= 64) { f_Block(l_arrH, l_pP); l_pP += 64; l_nLeft -= 64; }
    // the end: the rest, a 1 bit, zeros, the length in bits (little-endian), in one or two blocks
    unsigned char l_arrTail[128] = {0};
    if (l_nLeft) std::memcpy(l_arrTail, l_pP, l_nLeft);
    l_arrTail[l_nLeft] = 0x80;
    const size_t l_nTail = l_nLeft < 56 ? 64 : 128;
    const uint64_t l_u64Bits = (uint64_t)l_nBytes * 8u;
    for (int l_iI = 0; l_iI < 8; l_iI++) l_arrTail[l_nTail - 8 + l_iI] = (unsigned char)(l_u64Bits >> (8 * l_iI));
    f_Block(l_arrH, l_arrTail);
    if (l_nTail == 128) f_Block(l_arrH, l_arrTail + 64);
    static const char* const l_pszHex = "0123456789abcdef";
    std::string l_strOut(32, '0');
    for (int l_iI = 0; l_iI < 16; l_iI++) {
        const unsigned l_uByte = (l_arrH[l_iI / 4] >> (8 * (l_iI % 4))) & 0xffu;
        l_strOut[(size_t)l_iI * 2] = l_pszHex[l_uByte >> 4];
        l_strOut[(size_t)l_iI * 2 + 1] = l_pszHex[l_uByte & 15];
    }
    return l_strOut;
}

}  // namespace toms
