// packed_model.cpp -- see packed_model.h. The layout (little-endian), written by tools/web/pack_glb.py:
//
//   "TOMSG1", u64 unpacked size, zlib of:
//     u32 JSON length, u32 stream count, the .glb's JSON (its bufferViews already laid out as below), then one stream per
//     bufferView: u8 kind, u8 components, u8 bytes a number, u8 0, u32 rows, u32 body length, [Rounded: components x
//     (f32 lowest, f32 step)], the body.
//   A Whole or Rounded body: for each component, for each byte of its numbers, that byte of every row. A number is the
//   difference from the row before, zigzag (0, -1, 1, -2, ... as 0, 1, 2, 3, ...).
#include "packed_model.h"

#include <json.hpp>
#include <stb_image.h>   // its zlib; the implementation is in stb_image_impl.cpp

#include <cstring>

namespace toms::gltf {

namespace {

constexpr char g_arrMagic[6] = {'T', 'O', 'M', 'S', 'G', '1'};
constexpr size_t g_nHead = sizeof g_arrMagic + 8;
constexpr uint64_t g_u64Most = 256ull * 1024 * 1024;   // no model is near this: a damaged size is not believed
constexpr uint32_t g_uGlb = 0x46546C67, g_uJsonChunk = 0x4E4F534A, g_uBinChunk = 0x004E4942;

enum class eStream : uint8_t { Raw = 0, Whole = 1, Rounded = 2 };

// The unpacked bytes, read front to back; a read past the end gives zeros and marks it damaged.
class cReader {
public:
    cReader(const uint8_t* l_pData, size_t l_nSize) : m_pData(l_pData), m_nSize(l_nSize) {}
    const uint8_t* f_Take(size_t l_nBytes) {
        if (!m_bOk || l_nBytes > m_nSize - m_nAt) { m_bOk = false; return nullptr; }
        const uint8_t* l_pAt = m_pData + m_nAt;
        m_nAt += l_nBytes;
        return l_pAt;
    }
    template <class T> T f_Read() {
        T l_tV{};
        if (const uint8_t* l_pP = f_Take(sizeof(T))) std::memcpy(&l_tV, l_pP, sizeof(T));
        return l_tV;
    }
    bool f_Ok() const { return m_bOk; }

private:
    const uint8_t* m_pData;
    size_t m_nSize, m_nAt = 0;
    bool m_bOk = true;
};

// One bufferView's bytes back; false when its lengths do not agree.
bool f_ReadStream(cReader& l_oIn, uint8_t* l_pOut, size_t l_nOut) {
    const eStream l_eKind = (eStream)l_oIn.f_Read<uint8_t>();
    const size_t l_nComps = l_oIn.f_Read<uint8_t>(), l_nWidth = l_oIn.f_Read<uint8_t>();
    l_oIn.f_Read<uint8_t>();
    const size_t l_nRows = l_oIn.f_Read<uint32_t>(), l_nBody = l_oIn.f_Read<uint32_t>();
    if (l_eKind == eStream::Raw) {
        const uint8_t* l_pBody = l_oIn.f_Take(l_nBody);
        if (!l_pBody || l_nBody != l_nOut) return false;
        std::memcpy(l_pOut, l_pBody, l_nBody);
        return true;
    }
    const bool l_bRounded = l_eKind == eStream::Rounded;
    if ((!l_bRounded && l_eKind != eStream::Whole) || l_nComps < 1 || l_nComps > 16 || (l_nWidth != 1 && l_nWidth != 2 && l_nWidth != 4)) return false;
    float l_arrLow[16] = {}, l_arrStep[16] = {};
    if (l_bRounded)
        for (size_t l_nC = 0; l_nC < l_nComps; l_nC++) {
            l_arrLow[l_nC] = l_oIn.f_Read<float>();
            l_arrStep[l_nC] = l_oIn.f_Read<float>();
        }
    const uint8_t* l_pBody = l_oIn.f_Take(l_nBody);
    const size_t l_nOutWidth = l_bRounded ? sizeof(float) : l_nWidth;
    if (!l_pBody || (uint64_t)l_nRows * l_nComps * l_nWidth != l_nBody || (uint64_t)l_nRows * l_nComps * l_nOutWidth != l_nOut) return false;
    const uint32_t l_uMask = l_nWidth == 4 ? 0xFFFFFFFFu : (1u << (8 * l_nWidth)) - 1u;
    for (size_t l_nC = 0; l_nC < l_nComps; l_nC++) {
        const uint8_t* l_pColumn = l_pBody + l_nC * l_nWidth * l_nRows;
        uint32_t l_uValue = 0;
        for (size_t l_nR = 0; l_nR < l_nRows; l_nR++) {
            uint32_t l_uZig = 0;
            for (size_t l_nB = 0; l_nB < l_nWidth; l_nB++) l_uZig |= (uint32_t)l_pColumn[l_nB * l_nRows + l_nR] << (8 * l_nB);
            l_uValue = (l_uValue + ((l_uZig >> 1) ^ (0u - (l_uZig & 1u)))) & l_uMask;
            uint8_t* l_pAt = l_pOut + (l_nR * l_nComps + l_nC) * l_nOutWidth;
            if (l_bRounded) {
                const float l_fV = l_arrLow[l_nC] + (float)l_uValue * l_arrStep[l_nC];
                std::memcpy(l_pAt, &l_fV, sizeof l_fV);
            } else {
                std::memcpy(l_pAt, &l_uValue, l_nWidth);
            }
        }
    }
    return true;
}

void f_Put(std::vector<uint8_t>& l_vOut, uint32_t l_uV) {
    const uint8_t* l_pP = (const uint8_t*)&l_uV;
    l_vOut.insert(l_vOut.end(), l_pP, l_pP + 4);
}

bool f_Rebuild(const uint8_t* l_pRaw, size_t l_nRaw, std::vector<uint8_t>& l_vGlb) {
    cReader l_oIn(l_pRaw, l_nRaw);
    const size_t l_nJson = l_oIn.f_Read<uint32_t>(), l_nStreams = l_oIn.f_Read<uint32_t>();
    const uint8_t* l_pJson = l_oIn.f_Take(l_nJson);
    if (!l_pJson) return false;
    const nlohmann::json l_jG = nlohmann::json::parse(l_pJson, l_pJson + l_nJson, nullptr, false);
    if (!l_jG.is_object()) return false;
    const nlohmann::json l_jViews = l_jG.value("bufferViews", nlohmann::json::array());   // name-ok: glTF's own words
    if (!l_jViews.is_array() || l_jViews.size() != l_nStreams) return false;
    std::vector<uint8_t> l_vBin;
    for (const nlohmann::json& l_jV : l_jViews) {
        if (!l_jV.is_object()) return false;
        const uint64_t l_u64At = l_jV.value("byteOffset", (uint64_t)0), l_u64Len = l_jV.value("byteLength", (uint64_t)0);   // name-ok: glTF's own words
        if (l_u64At > g_u64Most || l_u64Len > g_u64Most || l_u64At < l_vBin.size()) return false;
        l_vBin.resize((size_t)(l_u64At + l_u64Len));
        if (!f_ReadStream(l_oIn, l_vBin.data() + l_u64At, (size_t)l_u64Len)) return false;
    }
    l_vBin.resize((l_vBin.size() + 3) / 4 * 4);
    const size_t l_nJsonFull = (l_nJson + 3) / 4 * 4;
    l_vGlb.clear();
    l_vGlb.reserve(28 + l_nJsonFull + l_vBin.size());
    f_Put(l_vGlb, g_uGlb);
    f_Put(l_vGlb, 2);
    f_Put(l_vGlb, (uint32_t)(20 + l_nJsonFull + (l_vBin.empty() ? 0 : 8 + l_vBin.size())));
    f_Put(l_vGlb, (uint32_t)l_nJsonFull);
    f_Put(l_vGlb, g_uJsonChunk);
    l_vGlb.insert(l_vGlb.end(), l_pJson, l_pJson + l_nJson);
    l_vGlb.resize(20 + l_nJsonFull, ' ');
    if (!l_vBin.empty()) {
        f_Put(l_vGlb, (uint32_t)l_vBin.size());
        f_Put(l_vGlb, g_uBinChunk);
        l_vGlb.insert(l_vGlb.end(), l_vBin.begin(), l_vBin.end());
    }
    return l_oIn.f_Ok();
}

}  // namespace

bool f_IsPackedModel(const void* l_pData, size_t l_nSize) {
    return l_pData && l_nSize > g_nHead && std::memcmp(l_pData, g_arrMagic, sizeof g_arrMagic) == 0;
}

bool f_UnpackModel(const void* l_pData, size_t l_nSize, std::vector<uint8_t>& l_vGlb, std::string* l_pError) {
    bool l_bOk = false;
    if (f_IsPackedModel(l_pData, l_nSize)) {
        const char* l_pBytes = (const char*)l_pData;
        uint64_t l_u64Raw = 0;
        for (int l_iI = 0; l_iI < 8; l_iI++) l_u64Raw |= (uint64_t)(uint8_t)l_pBytes[sizeof g_arrMagic + (size_t)l_iI] << (8 * l_iI);
        int l_iOut = 0;
        char* l_pRaw = l_u64Raw <= g_u64Most
                           ? stbi_zlib_decode_malloc_guesssize(l_pBytes + g_nHead, (int)(l_nSize - g_nHead), (int)l_u64Raw, &l_iOut) : nullptr;
        if (l_pRaw) {
            l_bOk = (uint64_t)l_iOut == l_u64Raw && f_Rebuild((const uint8_t*)l_pRaw, (size_t)l_iOut, l_vGlb);
            stbi_image_free(l_pRaw);
        }
    }
    if (!l_bOk && l_pError) *l_pError = "a packed model that is damaged";
    return l_bOk;
}

}  // namespace toms::gltf
