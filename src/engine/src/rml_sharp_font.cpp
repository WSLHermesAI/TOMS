// rml_sharp_font.cpp -- see rml_sharp_font.h.
#include "rml_sharp_font.h"

#include "perf.h"

#include <RmlUi/Core/Mesh.h>
#include <RmlUi/Core/TextShapingContext.h>

// RmlUi's own engine and its outline (RmlUi's private headers; the library is linked statically)
#include "FontEffectOutline.h"
#include "FontEngineDefault/FontEngineInterfaceDefault.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#if defined(_M_X64) || defined(__SSE2__)
#include <emmintrin.h>
#define TOMS_SSE2
#endif

namespace toms::next {

namespace {

// The outline of a letter, made fast. RmlUi draws every letter of a face again when a text brings one it has not drawn
// yet (Chinese does all the time), and its own filter is slow in a Debug build: frames of 0.3 to 0.7 s in a fight's first
// shots (the owner, 2026-12-30). The same picture, sixteen pixels at a time: each is the strongest of the letter's round
// it, weaker past the width. Optimised in Debug too: it is the one place there where a frame waits for a loop.
#ifdef _MSC_VER
#pragma runtime_checks("", off)
#pragma optimize("gt", on)
#endif
struct sOutlineJob {
    const Rml::byte* m_pFrom; int m_iStep, m_iW, m_iH;    // the letter: bytes a pixel (4: a colour letter's alpha), its size
    int m_iReach;                                         // the outline's width
    Rml::byte* m_pTo; int m_iToStride;                    // RGBA, m_iW + 2 x reach by m_iH + 2 x reach
    Rml::byte* m_pPlain; Rml::byte* m_pWeak; Rml::byte* m_pSum;   // rows of f_Row(...) bytes, zero
    static int f_Row(int l_iPixels) { return (l_iPixels + 31) & ~15; }   // room for whole sixteens
};

void f_DrawOutline(const sOutlineJob& l_oJ) {
    const int l_iRow = sOutlineJob::f_Row(l_oJ.m_iW), l_iDimX = l_oJ.m_iW + 2 * l_oJ.m_iReach, l_iDimY = l_oJ.m_iH + 2 * l_oJ.m_iReach;
    const int l_iSumRow = sOutlineJob::f_Row(l_iDimX);
    for (int l_iY = 0; l_iY < l_oJ.m_iH; ++l_iY)
        for (int l_iX = 0; l_iX < l_oJ.m_iW; ++l_iX) l_oJ.m_pPlain[l_iY * l_iRow + l_iX] = l_oJ.m_pFrom[(l_iY * l_oJ.m_iW + l_iX) * l_oJ.m_iStep + l_oJ.m_iStep - 1];
    for (int l_iDy = -l_oJ.m_iReach; l_iDy <= l_oJ.m_iReach; ++l_iDy)
        for (int l_iDx = -l_oJ.m_iReach; l_iDx <= l_oJ.m_iReach; ++l_iDx) {
            const float l_fFar = std::sqrt((float)(l_iDx * l_iDx + l_iDy * l_iDy));
            const float l_fWeight = l_fFar > (float)l_oJ.m_iReach ? (float)(l_oJ.m_iReach + 1) - l_fFar : 1.0f;
            if (l_fWeight <= 0.0f) continue;
            const Rml::byte* l_pFrom = l_oJ.m_pPlain;
            if (l_fWeight < 1.0f) {
                Rml::byte l_arrBy[256];
                for (int l_iV = 0; l_iV < 256; ++l_iV) l_arrBy[l_iV] = (Rml::byte)((float)l_iV * l_fWeight);
                for (int l_iI = 0; l_iI < l_iRow * l_oJ.m_iH; ++l_iI) l_oJ.m_pWeak[l_iI] = l_arrBy[l_oJ.m_pPlain[l_iI]];
                l_pFrom = l_oJ.m_pWeak;
            }
            for (int l_iY = 0; l_iY < l_oJ.m_iH; ++l_iY) {
                Rml::byte* l_pTo = l_oJ.m_pSum + (l_iY + l_oJ.m_iReach + l_iDy) * l_iSumRow + l_oJ.m_iReach + l_iDx;
                const Rml::byte* l_pRow = l_pFrom + l_iY * l_iRow;
                for (int l_iX = 0; l_iX < l_oJ.m_iW; l_iX += 16) {
#ifdef TOMS_SSE2
                    _mm_storeu_si128((__m128i*)(l_pTo + l_iX), _mm_max_epu8(_mm_loadu_si128((const __m128i*)(l_pTo + l_iX)), _mm_loadu_si128((const __m128i*)(l_pRow + l_iX))));
#else
                    for (int l_iI = l_iX; l_iI < l_iX + 16; ++l_iI) if (l_pRow[l_iI] > l_pTo[l_iI]) l_pTo[l_iI] = l_pRow[l_iI];
#endif
                }
            }
        }
    for (int l_iY = 0; l_iY < l_iDimY; ++l_iY)
        for (int l_iX = 0; l_iX < l_iDimX; ++l_iX) {
            Rml::byte* l_pTo = l_oJ.m_pTo + l_iY * l_oJ.m_iToStride + l_iX * 4;
            l_pTo[0] = l_pTo[1] = l_pTo[2] = l_pTo[3] = l_oJ.m_pSum[l_iY * l_iSumRow + l_iX];
        }
}
#ifdef _MSC_VER
#pragma optimize("", on)
#pragma runtime_checks("", restore)
#endif

class cFastOutline final : public Rml::FontEffectOutline {
public:
    void GenerateGlyphTexture(Rml::byte* l_pOut, Rml::Vector2i l_oDim, int l_iStride, const Rml::FontGlyph& l_oGlyph) const override {
        const int l_iW = l_oGlyph.bitmap_dimensions.x, l_iH = l_oGlyph.bitmap_dimensions.y, l_iReach = (l_oDim.x - l_iW) / 2;
        if (!l_oGlyph.bitmap_data || l_iW <= 0 || l_iH <= 0 || l_iReach <= 0 || l_oDim.x != l_iW + 2 * l_iReach || l_oDim.y != l_iH + 2 * l_iReach) {
            FontEffectOutline::GenerateGlyphTexture(l_pOut, l_oDim, l_iStride, l_oGlyph);
            return;
        }
        toms::perf::cScope l_oP(toms::perf::section::g_pszRenderUiOutline);
        const size_t l_nLetter = (size_t)sOutlineJob::f_Row(l_iW) * l_iH, l_nSum = (size_t)sOutlineJob::f_Row(l_oDim.x) * l_oDim.y;
        m_vRoom.assign(l_nLetter * 2 + l_nSum, 0);
        f_DrawOutline({l_oGlyph.bitmap_data, l_oGlyph.color_format == Rml::ColorFormat::RGBA8 ? 4 : 1, l_iW, l_iH, l_iReach, l_pOut, l_iStride,
                       m_vRoom.data(), m_vRoom.data() + l_nLetter, m_vRoom.data() + l_nLetter * 2});
    }

private:
    mutable std::vector<Rml::byte> m_vRoom;   // kept from letter to letter
};

}  // namespace

cSharpFontEngine::cSharpFontEngine() : m_upInner(std::make_unique<Rml::FontEngineInterfaceDefault>()) {}
cSharpFontEngine::~cSharpFontEngine() = default;

void cSharpFontEngine::f_SetPixelScale(float l_fScale) {
    const float l_fStep = std::round(std::clamp(l_fScale, 0.25f, 8.0f) * 32.0f) / 32.0f;
    if (l_fStep == m_fScale) return;
    m_fScale = l_fStep;
    m_iVersion++;           // RmlUi asks (GetVersion) and makes its text again
    m_mapScaled.clear();
    for (sFace& l_oF : m_dqFaces) f_Resolve(l_oF);
}

void cSharpFontEngine::Initialize() { m_upInner->Initialize(); }

void cSharpFontEngine::Shutdown() {
    m_dqFaces.clear();
    m_mapScaled.clear();
    m_upInner->Shutdown();
}

bool cSharpFontEngine::LoadFontFace(const Rml::String& l_strFile, int l_iFace, bool l_bFallback, Rml::Style::FontWeight l_eWeight) {
    return m_upInner->LoadFontFace(l_strFile, l_iFace, l_bFallback, l_eWeight);
}
bool cSharpFontEngine::LoadFontFace(const Rml::String& l_strFile, int l_iFace, const Rml::String& l_strFamily, Rml::Style::FontStyle l_eStyle,
                                    Rml::Style::FontWeight l_eWeight, bool l_bFallback) {
    return m_upInner->LoadFontFace(l_strFile, l_iFace, l_strFamily, l_eStyle, l_eWeight, l_bFallback);
}
bool cSharpFontEngine::LoadFontFace(Rml::Span<const Rml::byte> l_oData, int l_iFace, const Rml::String& l_strFamily, Rml::Style::FontStyle l_eStyle,
                                    Rml::Style::FontWeight l_eWeight, bool l_bFallback) {
    return m_upInner->LoadFontFace(l_oData, l_iFace, l_strFamily, l_eStyle, l_eWeight, l_bFallback);
}

void cSharpFontEngine::f_Resolve(sFace& l_oF) {
    const int l_iReal = std::max(1, (int)std::lround((float)l_oF.m_iSize * m_fScale));
    l_oF.m_u64Inner = m_upInner->GetFontFaceHandle(l_oF.m_strFamily, l_oF.m_eStyle, l_oF.m_eWeight, l_iReal);
    if (!l_oF.m_u64Inner) return;
    l_oF.m_oMetrics = m_upInner->GetFontMetrics(l_oF.m_u64Inner);
    if (m_fScale == 1.0f) return;
    l_oF.m_oMetrics.size = l_oF.m_iSize;
    for (float* l_pV : {&l_oF.m_oMetrics.ascent, &l_oF.m_oMetrics.descent, &l_oF.m_oMetrics.line_spacing, &l_oF.m_oMetrics.x_height,
                        &l_oF.m_oMetrics.underline_position, &l_oF.m_oMetrics.underline_thickness})
        *l_pV /= m_fScale;
}

Rml::FontFaceHandle cSharpFontEngine::GetFontFaceHandle(const Rml::String& l_strFamily, Rml::Style::FontStyle l_eStyle,
                                                        Rml::Style::FontWeight l_eWeight, int l_iSize) {
    for (size_t l_nI = 0; l_nI < m_dqFaces.size(); ++l_nI) {
        const sFace& l_oF = m_dqFaces[l_nI];
        if (l_oF.m_iSize == l_iSize && l_oF.m_eStyle == l_eStyle && l_oF.m_eWeight == l_eWeight && l_oF.m_strFamily == l_strFamily)
            return l_oF.m_u64Inner ? (Rml::FontFaceHandle)(l_nI + 1) : 0;
    }
    sFace l_oNew;
    l_oNew.m_strFamily = l_strFamily;
    l_oNew.m_eStyle = l_eStyle;
    l_oNew.m_eWeight = l_eWeight;
    l_oNew.m_iSize = l_iSize;
    f_Resolve(l_oNew);
    if (!l_oNew.m_u64Inner) return 0;   // not loaded (yet): asked again next time
    m_dqFaces.push_back(std::move(l_oNew));
    return (Rml::FontFaceHandle)m_dqFaces.size();
}

// An outline as wide on the screen as before: its width x scale. Its width is what it adds round a letter. The other
// effects (one glow, the boss's name) keep their own pixels.
Rml::SharedPtr<const Rml::FontEffect> cSharpFontEngine::f_ScaledEffect(const Rml::SharedPtr<const Rml::FontEffect>& l_spEffect) {
    if (!dynamic_cast<const Rml::FontEffectOutline*>(l_spEffect.get())) return l_spEffect;
    Rml::Vector2i l_oOrigin(0, 0), l_oSize(1, 1);
    l_spEffect->GetGlyphMetrics(l_oOrigin, l_oSize, Rml::FontGlyph{});
    const int l_iWidth = std::max(1, (int)std::lround((float)-l_oOrigin.x * m_fScale));
    const Rml::Colourb l_oC = l_spEffect->GetColour();
    const size_t l_nColour = (size_t)l_oC.red << 24 | (size_t)l_oC.green << 16 | (size_t)l_oC.blue << 8 | (size_t)l_oC.alpha;
    const size_t l_nKey = (l_spEffect->GetFingerprint() * 1099511628211ull) ^ (l_nColour * 31u + (size_t)l_iWidth);
    auto& l_spOut = m_mapScaled[l_nKey];
    if (!l_spOut) {
        auto l_spNew = Rml::MakeShared<cFastOutline>();
        if (!l_spNew->Initialise(l_iWidth)) return l_spOut = l_spEffect;
        l_spNew->SetColour(l_oC);
        l_spNew->SetLayer(l_spEffect->GetLayer());
        l_spNew->SetFingerprint(l_spEffect->GetFingerprint() * 131u + (size_t)l_iWidth);
        l_spOut = l_spNew;
    }
    return l_spOut;
}

Rml::FontEffectsHandle cSharpFontEngine::PrepareFontEffects(Rml::FontFaceHandle l_u64Handle, const Rml::FontEffectList& l_vEffects) {
    if (l_vEffects.empty() || !l_u64Handle) return 0;
    sFace& l_oF = f_Face(l_u64Handle);
    for (size_t l_nI = 0; l_nI < l_oF.m_vEffects.size(); ++l_nI)
        if (l_oF.m_vEffects[l_nI].m_vAsked == l_vEffects) return (Rml::FontEffectsHandle)(l_nI + 1);
    sEffects l_oNew;
    l_oNew.m_vAsked = l_vEffects;
    l_oF.m_vEffects.push_back(std::move(l_oNew));
    return (Rml::FontEffectsHandle)l_oF.m_vEffects.size();
}

const Rml::FontMetrics& cSharpFontEngine::GetFontMetrics(Rml::FontFaceHandle l_u64Handle) { return f_Face(l_u64Handle).m_oMetrics; }

int cSharpFontEngine::GetStringWidth(Rml::FontFaceHandle l_u64Handle, Rml::StringView l_oString, const Rml::TextShapingContext& l_oCtx,
                                     Rml::Character l_ePriorCharacter) {
    Rml::TextShapingContext l_oReal = l_oCtx;
    l_oReal.letter_spacing = l_oCtx.letter_spacing * m_fScale;
    const int l_iW = m_upInner->GetStringWidth(f_Face(l_u64Handle).m_u64Inner, l_oString, l_oReal, l_ePriorCharacter);
    return m_fScale == 1.0f ? l_iW : (int)std::lround((float)l_iW / m_fScale);
}

int cSharpFontEngine::GenerateString(Rml::RenderManager& l_oRenderManager, Rml::FontFaceHandle l_u64Face, Rml::FontEffectsHandle l_u64Effects,
                                     Rml::StringView l_oString, Rml::Vector2f l_oPosition, Rml::ColourbPremultiplied l_oColour, float l_fOpacity,
                                     const Rml::TextShapingContext& l_oCtx, Rml::TexturedMeshList& l_vMeshList) {
    sFace& l_oF = f_Face(l_u64Face);
    Rml::FontEffectsHandle l_u64InnerFx = 0;
    if (l_u64Effects) {
        sEffects& l_oE = l_oF.m_vEffects[(size_t)l_u64Effects - 1];
        if (l_oE.m_iMadeFor != m_iVersion) {
            Rml::FontEffectList l_vReal;
            for (const auto& l_spE : l_oE.m_vAsked) l_vReal.push_back(f_ScaledEffect(l_spE));
            l_oE.m_u64Inner = m_upInner->PrepareFontEffects(l_oF.m_u64Inner, l_vReal);
            l_oE.m_iMadeFor = m_iVersion;
        }
        l_u64InnerFx = l_oE.m_u64Inner;
    }
    if (m_fScale == 1.0f)
        return m_upInner->GenerateString(l_oRenderManager, l_oF.m_u64Inner, l_u64InnerFx, l_oString, l_oPosition, l_oColour, l_fOpacity, l_oCtx, l_vMeshList);
    Rml::TextShapingContext l_oReal = l_oCtx;
    l_oReal.letter_spacing = l_oCtx.letter_spacing * m_fScale;
    // on whole screen pixels, so a letter's picture is shown pixel for pixel (rml_ui.cpp puts the element there too)
    const Rml::Vector2f l_oAt(std::round(l_oPosition.x * m_fScale), std::round(l_oPosition.y * m_fScale));
    // RmlUi adds a text's lines to the same meshes, one call a line: only this line's corners are divided
    std::vector<size_t> l_vBefore;
    for (const Rml::TexturedMesh& l_oM : l_vMeshList) l_vBefore.push_back(l_oM.mesh.vertices.size());
    const int l_iW = m_upInner->GenerateString(l_oRenderManager, l_oF.m_u64Inner, l_u64InnerFx, l_oString, l_oAt, l_oColour, l_fOpacity, l_oReal, l_vMeshList);
    for (size_t l_nM = 0; l_nM < l_vMeshList.size(); ++l_nM) {
        auto& l_vV = l_vMeshList[l_nM].mesh.vertices;
        for (size_t l_nV = l_nM < l_vBefore.size() ? l_vBefore[l_nM] : 0; l_nV < l_vV.size(); ++l_nV) l_vV[l_nV].position = l_vV[l_nV].position / m_fScale;
    }
    return (int)std::lround((float)l_iW / m_fScale);
}

int cSharpFontEngine::GetVersion(Rml::FontFaceHandle l_u64Handle) {
    return m_upInner->GetVersion(f_Face(l_u64Handle).m_u64Inner) + m_iVersion * 100000;
}

void cSharpFontEngine::ReleaseFontResources() {   // RmlUi drops every handle after this
    m_dqFaces.clear();
    m_mapScaled.clear();
    m_upInner->ReleaseFontResources();
}

}  // namespace toms::next
