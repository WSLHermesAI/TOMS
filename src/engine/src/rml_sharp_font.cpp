// rml_sharp_font.cpp -- see rml_sharp_font.h.
#include "rml_sharp_font.h"

#include <RmlUi/Core/Mesh.h>
#include <RmlUi/Core/TextShapingContext.h>

// RmlUi's own engine and its outline (RmlUi's private headers; the library is linked statically)
#include "FontEffectOutline.h"
#include "FontEngineDefault/FontEngineInterfaceDefault.h"

#include <algorithm>
#include <cmath>

namespace toms::next {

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
    if (l_iWidth == -l_oOrigin.x) return l_spEffect;
    const Rml::Colourb l_oC = l_spEffect->GetColour();
    const size_t l_nColour = (size_t)l_oC.red << 24 | (size_t)l_oC.green << 16 | (size_t)l_oC.blue << 8 | (size_t)l_oC.alpha;
    const size_t l_nKey = (l_spEffect->GetFingerprint() * 1099511628211ull) ^ (l_nColour * 31u + (size_t)l_iWidth);
    auto& l_spOut = m_mapScaled[l_nKey];
    if (!l_spOut) {
        auto l_spNew = Rml::MakeShared<Rml::FontEffectOutline>();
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
