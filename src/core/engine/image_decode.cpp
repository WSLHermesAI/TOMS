// image_decode.cpp -- see image_decode.h.
#include "image_decode.h"

#include <stb_image.h>
#include <webp/decode.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace toms {

namespace {
const char* g_pszImageError = "";
}

bool f_IsWebp(const void* l_pData, size_t l_nSize) {
    const unsigned char* l_pB = (const unsigned char*)l_pData;
    return l_nSize >= 12 && std::memcmp(l_pB, "RIFF", 4) == 0 && std::memcmp(l_pB + 8, "WEBP", 4) == 0;
}

unsigned char* f_DecodeImageRgba(const void* l_pData, size_t l_nSize, int* l_pW, int* l_pH) {
    g_pszImageError = "";
    if (!l_pData || l_nSize == 0) { g_pszImageError = "no data"; return nullptr; }
    if (f_IsWebp(l_pData, l_nSize)) {
        int l_iW = 0, l_iH = 0;
        if (!WebPGetInfo((const uint8_t*)l_pData, l_nSize, &l_iW, &l_iH) || l_iW <= 0 || l_iH <= 0) {
            g_pszImageError = "not a readable WebP";
            return nullptr;
        }
        const size_t l_nBytes = (size_t)l_iW * l_iH * 4;
        unsigned char* l_pPx = (unsigned char*)std::malloc(l_nBytes);   // malloc: freed like stb_image's pixels
        if (!l_pPx) { g_pszImageError = "out of memory"; return nullptr; }
        if (!WebPDecodeRGBAInto((const uint8_t*)l_pData, l_nSize, l_pPx, l_nBytes, l_iW * 4)) {
            std::free(l_pPx);
            g_pszImageError = "WebP decoding failed";
            return nullptr;
        }
        *l_pW = l_iW;
        *l_pH = l_iH;
        return l_pPx;
    }
    int l_iCh = 0;
    unsigned char* l_pPx = stbi_load_from_memory((const stbi_uc*)l_pData, (int)l_nSize, l_pW, l_pH, &l_iCh, 4);
    if (!l_pPx) g_pszImageError = stbi_failure_reason() ? stbi_failure_reason() : "cannot decode";
    return l_pPx;
}

namespace {
constexpr char g_arrPacked[6] = {'T', 'O', 'M', 'S', 'Z', '1'};
constexpr size_t g_nPackedHead = sizeof g_arrPacked + 8;
}  // namespace

bool f_IsPackedTexture(const void* l_pData, size_t l_nSize) {
    return l_pData && l_nSize > g_nPackedHead && std::memcmp(l_pData, g_arrPacked, sizeof g_arrPacked) == 0;
}

bool f_UnpackTexture(const void* l_pData, size_t l_nSize, std::string& l_strKtx, std::string* l_pError) {
    uint64_t l_u64Raw = 0;
    int l_iOut = 0;
    char* l_pRaw = nullptr;
    if (f_IsPackedTexture(l_pData, l_nSize)) {
        const char* l_pBytes = (const char*)l_pData;
        for (int l_iI = 0; l_iI < 8; l_iI++) l_u64Raw |= (uint64_t)(unsigned char)l_pBytes[sizeof g_arrPacked + (size_t)l_iI] << (8 * l_iI);
        l_pRaw = stbi_zlib_decode_malloc_guesssize(l_pBytes + g_nPackedHead, (int)(l_nSize - g_nPackedHead), (int)l_u64Raw, &l_iOut);
    }
    const bool l_bOk = l_pRaw && (uint64_t)l_iOut == l_u64Raw;
    if (l_bOk) l_strKtx.assign(l_pRaw, (size_t)l_iOut);
    else if (l_pError) *l_pError = "cannot unpack the texture";
    if (l_pRaw) stbi_image_free(l_pRaw);
    return l_bOk;
}

void f_ImageFree(unsigned char* l_pPixels) { std::free(l_pPixels); }

const char* f_ImageError() { return g_pszImageError; }

}  // namespace toms
