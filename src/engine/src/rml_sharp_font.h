// rml_sharp_font.h -- RmlUi's text drawn at the screen's real pixels (desktop and Android).
//
// The UI is laid out on the design canvas (768 px on its short side, canvas.h) and scaled to the screen. RmlUi's own
// font engine (FreeType) draws an 18 px letter 18 pixels high, so at 1920 x 1080 it was stretched 1.4 times: blurred.
// This engine sits in front of it: it asks for the letter at size x scale, and hands RmlUi its widths, its metrics and
// its quads divided by the scale again. The layout stays in design pixels; the letters are sharp on every screen.
// The web has its own engine that does the same (rml_canvas_font.h).
#pragma once
#include <RmlUi/Core/FontEffect.h>
#include <RmlUi/Core/FontEngineInterface.h>
#include <RmlUi/Core/FontMetrics.h>

#include <deque>
#include <memory>
#include <unordered_map>
#include <vector>

namespace toms::next {

class cSharpFontEngine final : public Rml::FontEngineInterface {
public:
    cSharpFontEngine();
    ~cSharpFontEngine() override;
    // Backbuffer pixels per design pixel. Kept in steps of 1/32 (1080 / 768 = 45/32 exactly), so a window being dragged
    // does not draw every letter again on every frame. RmlUi makes its text again when it changes.
    void f_SetPixelScale(float l_fScale);
    float f_PixelScale() const { return m_fScale; }

    // ---- Rml::FontEngineInterface ----
    void Initialize() override;
    void Shutdown() override;
    bool LoadFontFace(const Rml::String& l_strFile, int l_iFace, bool l_bFallback, Rml::Style::FontWeight l_eWeight) override;
    bool LoadFontFace(const Rml::String& l_strFile, int l_iFace, const Rml::String& l_strFamily, Rml::Style::FontStyle l_eStyle,
                      Rml::Style::FontWeight l_eWeight, bool l_bFallback) override;
    bool LoadFontFace(Rml::Span<const Rml::byte> l_oData, int l_iFace, const Rml::String& l_strFamily, Rml::Style::FontStyle l_eStyle,
                      Rml::Style::FontWeight l_eWeight, bool l_bFallback) override;
    Rml::FontFaceHandle GetFontFaceHandle(const Rml::String& l_strFamily, Rml::Style::FontStyle l_eStyle,
                                          Rml::Style::FontWeight l_eWeight, int l_iSize) override;
    Rml::FontEffectsHandle PrepareFontEffects(Rml::FontFaceHandle l_u64Handle, const Rml::FontEffectList& l_vEffects) override;
    const Rml::FontMetrics& GetFontMetrics(Rml::FontFaceHandle l_u64Handle) override;
    int GetStringWidth(Rml::FontFaceHandle l_u64Handle, Rml::StringView l_oString, const Rml::TextShapingContext& l_oCtx,
                       Rml::Character l_ePriorCharacter) override;
    int GenerateString(Rml::RenderManager& l_oRenderManager, Rml::FontFaceHandle l_u64Face, Rml::FontEffectsHandle l_u64Effects,
                       Rml::StringView l_oString, Rml::Vector2f l_oPosition, Rml::ColourbPremultiplied l_oColour, float l_fOpacity,
                       const Rml::TextShapingContext& l_oCtx, Rml::TexturedMeshList& l_vMeshList) override;
    int GetVersion(Rml::FontFaceHandle l_u64Handle) override;
    void ReleaseFontResources() override;

private:
    struct sEffects {                       // one list of font effects (outline, glow) as asked for
        Rml::FontEffectList m_vAsked;
        Rml::FontEffectsHandle m_u64Inner = 0;
        int m_iMadeFor = -1;                // the scale's number (m_iVersion) m_u64Inner was made for
    };
    struct sFace {
        Rml::String m_strFamily;
        Rml::Style::FontStyle m_eStyle{};
        Rml::Style::FontWeight m_eWeight{};
        int m_iSize = 16;                   // design px
        Rml::FontFaceHandle m_u64Inner = 0; // the same face at size x scale
        Rml::FontMetrics m_oMetrics{};      // in design px
        std::vector<sEffects> m_vEffects;   // FontEffectsHandle = index + 1
    };
    sFace& f_Face(Rml::FontFaceHandle l_u64Handle) { return m_dqFaces[(size_t)l_u64Handle - 1]; }
    void f_Resolve(sFace& l_oF);            // the inner face and the metrics at this scale
    Rml::SharedPtr<const Rml::FontEffect> f_ScaledEffect(const Rml::SharedPtr<const Rml::FontEffect>& l_spEffect);

    std::unique_ptr<Rml::FontEngineInterface> m_upInner;   // RmlUi's own engine
    std::deque<sFace> m_dqFaces;                           // FontFaceHandle = index + 1 (a deque: references stay)
    std::unordered_map<size_t, Rml::SharedPtr<const Rml::FontEffect>> m_mapScaled;   // outlines at this scale, by their fingerprint
    float m_fScale = 1.0f;
    int m_iVersion = 1;
};

}  // namespace toms::next
