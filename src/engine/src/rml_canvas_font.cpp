// rml_canvas_font.cpp -- see rml_canvas_font.h. Emscripten only.
#include "rml_canvas_font.h"

#include <RmlUi/Core/Mesh.h>
#include <RmlUi/Core/MeshUtilities.h>
#include <RmlUi/Core/StringUtilities.h>   // Rml::StringView
#include <RmlUi/Core/TextShapingContext.h>
#include <bgfx/bgfx.h>

#include <emscripten/emscripten.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <vector>

namespace {

// One shared scratch canvas. Setting canvas.width also resets the 2D context, so every call sets
// the font state it needs.
// An EM_JS parameter's C++ name is also its JavaScript name: renaming one means renaming it in the body.
EM_JS(void, toms_text_metrics, (const char* l_pszFont, const char* l_pszLang, float l_fSize, float* l_pOut), {
    if (!Module.__tomsText) {
        var c = document.createElement('canvas');
        c.width = 8; c.height = 8;
        Module.__tomsText = { canvas: c, ctx: c.getContext('2d', { willReadFrequently: true }) };
    }
    var t = Module.__tomsText;
    var ctx = t.ctx;
    t.canvas.lang = UTF8ToString(l_pszLang);
    if ('lang' in ctx) ctx.lang = UTF8ToString(l_pszLang);
    ctx.font = UTF8ToString(l_pszFont);
    var m = ctx.measureText('Mg漢');
    var asc = m.fontBoundingBoxAscent;
    var desc = m.fontBoundingBoxDescent;
    if (!(asc > 0)) asc = Math.max(m.actualBoundingBoxAscent || 0, l_fSize * 0.88);
    if (!(desc > 0)) desc = Math.max(m.actualBoundingBoxDescent || 0, l_fSize * 0.24);
    var x = ctx.measureText('x').actualBoundingBoxAscent || l_fSize * 0.5;
    HEAPF32[(l_pOut >> 2) + 0] = asc;
    HEAPF32[(l_pOut >> 2) + 1] = desc;
    HEAPF32[(l_pOut >> 2) + 2] = x;
    HEAPF32[(l_pOut >> 2) + 3] = ctx.measureText('…').width > 0 ? 1 : 0;
});

EM_JS(double, toms_text_width, (const char* l_pszFont, const char* l_pszLang, const char* l_pszText, float l_fLetterSpacing), {
    var t = Module.__tomsText;
    var ctx = t.ctx;
    if ('lang' in ctx) ctx.lang = UTF8ToString(l_pszLang);
    ctx.font = UTF8ToString(l_pszFont);
    if ('letterSpacing' in ctx) ctx.letterSpacing = l_fLetterSpacing + 'px';
    return ctx.measureText(UTF8ToString(l_pszText)).width;
});

// Cuts a text into the characters a reader sees (an accent stays with its letter, an emoji is one) and says where each one
// starts: l_pEnd = its end in the UTF-8 text, l_pX = its pen position in UI px. Returns how many (at most l_iMax).
// A character's place is the width of the text up to and with it, less its own: kerning and Chinese punctuation set
// close together come out as the browser would set the whole line.
EM_JS(int, toms_text_layout, (const char* l_pszFont, const char* l_pszLang, const char* l_pszText, float l_fLetterSpacing,
                              int l_iMax, int* l_pEnd, float* l_pX), {
    var t = Module.__tomsText;
    var ctx = t.ctx;
    var lang = UTF8ToString(l_pszLang);
    if ('lang' in ctx) ctx.lang = lang;
    ctx.font = UTF8ToString(l_pszFont);
    if ('letterSpacing' in ctx) ctx.letterSpacing = l_fLetterSpacing + 'px';
    var text = UTF8ToString(l_pszText);
    var parts;
    if (typeof Intl !== 'undefined' && Intl.Segmenter) {
        if (!t.segmenter) t.segmenter = new Intl.Segmenter(undefined, { granularity: 'grapheme' });
        parts = Array.from(t.segmenter.segment(text), function(s) { return s.segment; });
    } else {
        parts = Array.from(text);
    }
    var n = Math.min(parts.length, l_iMax);
    var end = 0;
    var soFar = "";
    for (var i = 0; i < n; i++) {
        var part = parts[i];
        soFar += part;
        for (var k = 0; k < part.length; k++) {
            var c = part.codePointAt(k);
            if (c > 0xffff) k++;
            end += c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
        }
        HEAP32[(l_pEnd >> 2) + i] = end;
        HEAPF32[(l_pX >> 2) + i] = ctx.measureText(soFar).width - ctx.measureText(part).width;
    }
    return n;
});

// How far a character's ink reaches from its pen position, UI px: left, right, up, down (left and up are positive).
EM_JS(void, toms_text_ink, (const char* l_pszFont, const char* l_pszLang, const char* l_pszText, float l_fLetterSpacing, int l_iRtl,
                            float* l_pOut), {
    var ctx = Module.__tomsText.ctx;
    if ('lang' in ctx) ctx.lang = UTF8ToString(l_pszLang);
    ctx.font = UTF8ToString(l_pszFont);
    if ('letterSpacing' in ctx) ctx.letterSpacing = l_fLetterSpacing + 'px';
    ctx.direction = l_iRtl ? 'rtl' : 'ltr';
    ctx.textAlign = 'left';
    var m = ctx.measureText(UTF8ToString(l_pszText));
    ctx.direction = 'ltr';
    HEAPF32[(l_pOut >> 2) + 0] = m.actualBoundingBoxLeft;
    HEAPF32[(l_pOut >> 2) + 1] = m.actualBoundingBoxRight;
    HEAPF32[(l_pOut >> 2) + 2] = m.actualBoundingBoxAscent;
    HEAPF32[(l_pOut >> 2) + 3] = m.actualBoundingBoxDescent;
});

// Draws `text` into a w x h buffer at `out`, one byte a pixel (how much of it the text covers); (x, baseline) in texture
// pixels, the text scaled by `scale`.
EM_JS(void, toms_text_render, (const char* l_pszFont, const char* l_pszLang, const char* l_pszText, float l_fLetterSpacing,
                               int l_iRtl, float l_fScale, float l_fX, float l_fBaseline, int l_iW, int l_iH, unsigned char* l_pOut), {
    var t = Module.__tomsText;
    var c = t.canvas;
    c.width = l_iW; c.height = l_iH;     // also clears it and resets the context
    var ctx = t.ctx;
    ctx.setTransform(l_fScale, 0, 0, l_fScale, l_fX, l_fBaseline);
    if ('lang' in ctx) ctx.lang = UTF8ToString(l_pszLang);
    ctx.font = UTF8ToString(l_pszFont);
    if ('letterSpacing' in ctx) ctx.letterSpacing = l_fLetterSpacing + 'px';
    ctx.direction = l_iRtl ? 'rtl' : 'ltr';
    ctx.textAlign = 'left';        // x is the left edge in both directions
    ctx.textBaseline = 'alphabetic';
    ctx.fillStyle = '#ffffff';
    ctx.fillText(UTF8ToString(l_pszText), 0, 0);
    var px = ctx.getImageData(0, 0, l_iW, l_iH).data;
    for (var i = 0, n = l_iW * l_iH; i < n; i++) HEAPU8[l_pOut + i] = px[i * 4 + 3];
});

constexpr size_t g_nMaxWidths = 8192;   // measured widths kept (numbers count up all the time)

}  // namespace

namespace toms::next {

void cCanvasFontEngine::f_SetLanguage(const std::string& l_strLangTag, const std::string& l_strCssFonts) {
    if (l_strLangTag == m_strLang && l_strCssFonts == m_strCssFonts) return;
    m_strLang = l_strLangTag;
    m_strCssFonts = l_strCssFonts;
    for (sFace& l_oF : m_vFaces) f_UpdateFace(l_oF);   // handles stay valid; their fonts and metrics change
    f_ClearCaches();
}

void cCanvasFontEngine::f_SetPixelScale(float l_fScale) {
    // Quarter steps, at least 1: a phone at 2.4x draws at 2.5x; a window drag doesn't re-render text
    // every frame.
    const float l_fS = std::max(1.0f, std::round(l_fScale * 4.0f) / 4.0f);
    if (l_fS == m_fScale) return;
    m_fScale = l_fS;
    f_ClearCaches();
}

void cCanvasFontEngine::f_ClearCaches() {
    for (sPageTexture& l_oP : m_vPages) {
        l_oP.m_oSource = Rml::CallbackTextureSource();   // RmlUi lets go of it first (its ReleaseTexture leaves a page alone)
        if (m_pPageHandles) m_pPageHandles->erase(l_oP.m_u64Handle);
        bgfx::destroy(bgfx::TextureHandle{(uint16_t)(l_oP.m_u64Handle - 1)});
    }
    m_vPages.clear();
    m_oAtlas.f_Clear();
    m_mapWidths.clear();
    ++m_iVersion;   // RmlUi regenerates every string's geometry
}

// Only here, never while a text is being built: a text of two lines asks for them one after the other, and dropping the
// textures at the second one took the first one's away before it was drawn -- RmlUi then threw, and the page stopped
// with "Script error" (2026-12-21, the F02 key's talk on a high-density screen).
void cCanvasFontEngine::f_BeginFrame() {
    if (m_oAtlas.f_ShouldClear()) f_ClearCaches();
    if (m_mapWidths.size() > g_nMaxWidths) m_mapWidths.clear();
}

void cCanvasFontEngine::f_UpdateFace(sFace& l_oF) {
    const std::string l_strStack = (l_oF.m_strFamily == "rmlui-debugger-font") ? std::string("sans-serif")
                            : (m_strCssFonts.empty() ? std::string("sans-serif") : m_strCssFonts);
    l_oF.m_strCss = std::string(l_oF.m_bItalic ? "italic " : "") + std::to_string(l_oF.m_iWeight) + " " + std::to_string(l_oF.m_iSize) + "px " + l_strStack;
    float l_arrM[4] = {0, 0, 0, 0};
    toms_text_metrics(l_oF.m_strCss.c_str(), m_strLang.c_str(), (float)l_oF.m_iSize, l_arrM);
    l_oF.m_oMetrics.size = l_oF.m_iSize;
    l_oF.m_oMetrics.ascent = l_arrM[0];
    l_oF.m_oMetrics.descent = l_arrM[1];
    l_oF.m_oMetrics.line_spacing = l_arrM[0] + l_arrM[1];
    l_oF.m_oMetrics.x_height = l_arrM[2];
    l_oF.m_oMetrics.underline_position = std::max(1.0f, l_oF.m_iSize * 0.1f);
    l_oF.m_oMetrics.underline_thickness = std::max(1.0f, l_oF.m_iSize / 16.0f);
    l_oF.m_oMetrics.has_ellipsis = l_arrM[3] > 0.5f;
}

Rml::FontFaceHandle cCanvasFontEngine::GetFontFaceHandle(const Rml::String& l_strFamily, Rml::Style::FontStyle l_eStyle,
                                                        Rml::Style::FontWeight l_eWeight, int l_iSize) {
    const bool l_bItalic = l_eStyle == Rml::Style::FontStyle::Italic;
    const int l_iW = l_eWeight == Rml::Style::FontWeight::Auto ? 400 : (int)l_eWeight;
    for (size_t l_nI = 0; l_nI < m_vFaces.size(); l_nI++) {
        const sFace& l_oF = m_vFaces[l_nI];
        if (l_oF.m_strFamily == l_strFamily && l_oF.m_bItalic == l_bItalic && l_oF.m_iWeight == l_iW && l_oF.m_iSize == l_iSize) return (Rml::FontFaceHandle)(l_nI + 1);
    }
    sFace l_oF;
    l_oF.m_strFamily = l_strFamily;
    l_oF.m_bItalic = l_bItalic;
    l_oF.m_iWeight = l_iW;
    l_oF.m_iSize = std::max(1, l_iSize);
    f_UpdateFace(l_oF);
    m_vFaces.push_back(l_oF);
    return (Rml::FontFaceHandle)m_vFaces.size();
}

const Rml::FontMetrics& cCanvasFontEngine::GetFontMetrics(Rml::FontFaceHandle l_u64Handle) {
    static const Rml::FontMetrics l_oNone{};
    if (l_u64Handle == 0 || l_u64Handle > m_vFaces.size()) return l_oNone;
    return m_vFaces[l_u64Handle - 1].m_oMetrics;
}

float cCanvasFontEngine::f_Measure(const sFace& l_oF, const std::string& l_strS, float l_fLetterSpacing) {
    std::string l_strKey = l_oF.m_strCss;
    l_strKey += '\x1f';
    l_strKey += std::to_string(l_fLetterSpacing);
    l_strKey += '\x1f';
    l_strKey += l_strS;
    auto l_itIt = m_mapWidths.find(l_strKey);
    if (l_itIt != m_mapWidths.end()) return l_itIt->second;
    const float l_fW = (float)toms_text_width(l_oF.m_strCss.c_str(), m_strLang.c_str(), l_strS.c_str(), l_fLetterSpacing);
    m_mapWidths.emplace(std::move(l_strKey), l_fW);
    return l_fW;
}

int cCanvasFontEngine::GetStringWidth(Rml::FontFaceHandle l_u64Handle, Rml::StringView l_oString, const Rml::TextShapingContext& l_oCtx,
                                     Rml::Character) {
    if (l_u64Handle == 0 || l_u64Handle > m_vFaces.size() || l_oString.begin() == l_oString.end()) return 0;
    return (int)std::lround(f_Measure(m_vFaces[l_u64Handle - 1], std::string(l_oString.begin(), l_oString.end()), l_oCtx.letter_spacing));
}

// The character's place in the atlas; a new one is drawn by the browser and sent to its page's texture.
const toms::sGlyphSpot& cCanvasFontEngine::f_Glyph(const sFace& l_oF, const std::string& l_strText, float l_fLetterSpacing, bool l_bRtl) {
    std::string l_strKey = l_oF.m_strCss;
    if (l_fLetterSpacing != 0.0f || l_bRtl) { l_strKey += '\x1f'; l_strKey += std::to_string(l_fLetterSpacing); l_strKey += l_bRtl ? 'R' : 'L'; }
    l_strKey += '\x1f';
    l_strKey += l_strText;
    if (const toms::sGlyphSpot* l_pS = m_oAtlas.f_Find(l_strKey)) return *l_pS;

    toms::sGlyphSpot l_oNew;
    float l_arrInk[4] = {0, 0, 0, 0};
    toms_text_ink(l_oF.m_strCss.c_str(), m_strLang.c_str(), l_strText.c_str(), l_fLetterSpacing, l_bRtl ? 1 : 0, l_arrInk);
    if (l_arrInk[0] + l_arrInk[1] > 0.0f && l_arrInk[2] + l_arrInk[3] > 0.0f) {   // (a space has no ink)
        const float l_fRoom = std::ceil(m_fScale) + 1.0f;   // the soft edge, and a little for a font that reaches past its box
        const int l_iLeft = (int)std::ceil(l_arrInk[0] * m_fScale + l_fRoom), l_iUp = (int)std::ceil(l_arrInk[2] * m_fScale + l_fRoom);
        l_oNew.m_iW = std::max(1, l_iLeft + (int)std::ceil(l_arrInk[1] * m_fScale + l_fRoom));
        l_oNew.m_iH = std::max(1, l_iUp + (int)std::ceil(l_arrInk[3] * m_fScale + l_fRoom));
        l_oNew.m_fOffX = (float)-l_iLeft;
        l_oNew.m_fOffY = (float)-l_iUp;
    }
    const toms::sGlyphSpot& l_oS = m_oAtlas.f_Add(l_strKey, l_oNew);
    if (l_oS.m_iPage < 0) return l_oS;
    while (m_vPages.size() < m_oAtlas.f_Pages().size()) f_AddPage();
    const bgfx::Memory* l_pMem = bgfx::alloc((uint32_t)(l_oS.m_iW * l_oS.m_iH));
    toms_text_render(l_oF.m_strCss.c_str(), m_strLang.c_str(), l_strText.c_str(), l_fLetterSpacing, l_bRtl ? 1 : 0, m_fScale,
                     -l_oS.m_fOffX, -l_oS.m_fOffY, l_oS.m_iW, l_oS.m_iH, l_pMem->data);
    // (bgfx does a frame's texture updates before its draws, so a character built now is there when its text is drawn)
    bgfx::updateTexture2D(bgfx::TextureHandle{(uint16_t)(m_vPages[(size_t)l_oS.m_iPage].m_u64Handle - 1)}, 0, 0, (uint16_t)l_oS.m_iX, (uint16_t)l_oS.m_iY,
                          (uint16_t)l_oS.m_iW, (uint16_t)l_oS.m_iH, l_pMem, (uint16_t)l_oS.m_iW);
    return l_oS;
}

void cCanvasFontEngine::f_AddPage() {
    const toms::cGlyphAtlas::sPage& l_oP = m_oAtlas.f_Pages()[m_vPages.size()];
    const bgfx::Memory* l_pClear = bgfx::alloc((uint32_t)(l_oP.m_iW * l_oP.m_iH));   // nothing drawn anywhere yet
    std::fill(l_pClear->data, l_pClear->data + l_pClear->size, (uint8_t)0);
    const bgfx::TextureHandle l_oT = bgfx::createTexture2D((uint16_t)l_oP.m_iW, (uint16_t)l_oP.m_iH, false, 1, bgfx::TextureFormat::R8, BGFX_SAMPLER_UVW_CLAMP);
    bgfx::updateTexture2D(l_oT, 0, 0, 0, 0, (uint16_t)l_oP.m_iW, (uint16_t)l_oP.m_iH, l_pClear, (uint16_t)l_oP.m_iW);
    sPageTexture l_oPage;
    l_oPage.m_u64Handle = (Rml::TextureHandle)l_oT.idx + 1;
    if (m_pPageHandles) m_pPageHandles->insert(l_oPage.m_u64Handle);
    const Rml::TextureHandle l_u64H = l_oPage.m_u64Handle;
    const Rml::Vector2i l_oDim(l_oP.m_iW, l_oP.m_iH);
    l_oPage.m_oSource = Rml::CallbackTextureSource([l_u64H, l_oDim](const Rml::CallbackTextureInterface& l_oTi) -> bool {
        l_oTi.SetTextureHandle(l_u64H, l_oDim);
        return true;
    });
    m_vPages.push_back(std::move(l_oPage));
}

int cCanvasFontEngine::GenerateString(Rml::RenderManager& l_oRenderManager, Rml::FontFaceHandle l_u64Handle, Rml::FontEffectsHandle,
                                     Rml::StringView l_oString, Rml::Vector2f l_oPosition, Rml::ColourbPremultiplied l_oColour,
                                     float, const Rml::TextShapingContext& l_oCtx, Rml::TexturedMeshList& l_vMeshList) {
    if (l_u64Handle == 0 || l_u64Handle > m_vFaces.size() || l_oString.begin() == l_oString.end()) return 0;
    const sFace& l_oF = m_vFaces[l_u64Handle - 1];
    const std::string l_strText(l_oString.begin(), l_oString.end());
    const bool l_bRtl = l_oCtx.text_direction == Rml::Style::Direction::Rtl;

    std::map<int, Rml::Mesh> l_mapMeshes;   // one a page the text uses
    auto l_fnPut = [&](const toms::sGlyphSpot& l_oS, float l_fPenX) {
        if (l_oS.m_iPage < 0) return;
        const toms::cGlyphAtlas::sPage& l_oP = m_oAtlas.f_Pages()[(size_t)l_oS.m_iPage];
        const float l_fPw = (float)l_oP.m_iW, l_fPh = (float)l_oP.m_iH;
        Rml::MeshUtilities::GenerateQuad(l_mapMeshes[l_oS.m_iPage],
            Rml::Vector2f(l_oPosition.x + l_fPenX + l_oS.m_fOffX / m_fScale, l_oPosition.y + l_oS.m_fOffY / m_fScale),
            Rml::Vector2f((float)l_oS.m_iW / m_fScale, (float)l_oS.m_iH / m_fScale), l_oColour,
            Rml::Vector2f((float)l_oS.m_iX / l_fPw, (float)l_oS.m_iY / l_fPh),
            Rml::Vector2f((float)(l_oS.m_iX + l_oS.m_iW) / l_fPw, (float)(l_oS.m_iY + l_oS.m_iH) / l_fPh));
    };
    if (l_bRtl || toms::cGlyphAtlas::f_NeedsWholeRun(l_strText)) {
        l_fnPut(f_Glyph(l_oF, l_strText, l_oCtx.letter_spacing, l_bRtl), 0.0f);   // letters that join: the browser draws the line whole
    } else {
        m_vEnds.resize(l_strText.size());   // (never more characters than bytes)
        m_vPens.resize(l_strText.size());
        const int l_iN = toms_text_layout(l_oF.m_strCss.c_str(), m_strLang.c_str(), l_strText.c_str(), l_oCtx.letter_spacing,
                                          (int)l_strText.size(), m_vEnds.data(), m_vPens.data());
        for (int l_iI = 0, l_iFrom = 0; l_iI < l_iN; l_iFrom = m_vEnds[(size_t)l_iI], l_iI++)
            l_fnPut(f_Glyph(l_oF, l_strText.substr((size_t)l_iFrom, (size_t)(m_vEnds[(size_t)l_iI] - l_iFrom)), 0.0f, false), m_vPens[(size_t)l_iI]);
    }
    for (auto& l_pairM : l_mapMeshes) {
        Rml::TexturedMesh l_oTm;
        l_oTm.mesh = std::move(l_pairM.second);
        l_oTm.texture = m_vPages[(size_t)l_pairM.first].m_oSource.GetTexture(l_oRenderManager);
        l_vMeshList.push_back(std::move(l_oTm));
    }
    return (int)std::lround(f_Measure(l_oF, l_strText, l_oCtx.letter_spacing));
}

}  // namespace toms::next
