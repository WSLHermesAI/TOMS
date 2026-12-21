// rml_canvas_font.h -- RmlUi font engine for the browser build: the browser draws the text.
//
// The web build ships no font file (docs/gameplay/01_RMLUI.md, "Fonts"). Instead of FreeType, this engine
// asks an HTML canvas: widths come from measureText(), and every character is drawn once per font and
// size with fillText() into a shared texture (glyph_atlas.h), one byte a pixel; a text is a quad per
// character, set where the browser would set it. Scripts whose letters change shape with their
// neighbours (Arabic/Persian, Indic, Thai, right-to-left runs) are drawn WHOLE, a line at a time, into
// the same textures, so the browser still does their shaping; CJK and emoji fallback use whatever
// fonts the device has.
//
// Fonts come from a CSS font list per language (text.json "web_font"), set with setLanguage().
// Strings are drawn at the screen's real pixel density (setPixelScale), so text stays sharp when
// the 1024x768 UI is scaled up on a phone. Emscripten only.
#pragma once
#include <RmlUi/Core/CallbackTexture.h>
#include <RmlUi/Core/FontEngineInterface.h>
#include <RmlUi/Core/FontMetrics.h>

#include "../../core/engine/glyph_atlas.h"

#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace toms::next {

class cCanvasFontEngine final : public Rml::FontEngineInterface {
public:
    // cssFonts: a CSS font-family list ("'PingFang TC', 'Microsoft JhengHei', sans-serif"); empty =
    // the browser's default. langTag: BCP 47 ("zh-TW"), picks the right CJK glyph variants.
    void f_SetLanguage(const std::string& l_strLangTag, const std::string& l_strCssFonts);
    // Backbuffer pixels per UI pixel (the letterbox scale). Rounded, so window resizes don't
    // re-render every character on every frame.
    void f_SetPixelScale(float l_fScale);
    // The render interface's list of the atlas pages: drawn as "how much is covered", never destroyed by RmlUi.
    void f_SetPageHandles(std::set<Rml::TextureHandle>* l_pHandles) { m_pPageHandles = l_pHandles; }
    // Before each context update: drops the drawn characters when they hold too much memory. Never while text is being
    // built or drawn (RmlUi still holds their textures then).
    void f_BeginFrame();

    // ---- Rml::FontEngineInterface ----
    bool LoadFontFace(const Rml::String&, int, bool, Rml::Style::FontWeight) override { return true; }
    bool LoadFontFace(const Rml::String&, int, const Rml::String&, Rml::Style::FontStyle, Rml::Style::FontWeight, bool) override { return true; }
    bool LoadFontFace(Rml::Span<const Rml::byte>, int, const Rml::String&, Rml::Style::FontStyle, Rml::Style::FontWeight, bool) override { return true; }
    Rml::FontFaceHandle GetFontFaceHandle(const Rml::String& l_strFamily, Rml::Style::FontStyle l_eStyle,
                                          Rml::Style::FontWeight l_eWeight, int l_iSize) override;
    Rml::FontEffectsHandle PrepareFontEffects(Rml::FontFaceHandle, const Rml::FontEffectList&) override { return 0; }
    const Rml::FontMetrics& GetFontMetrics(Rml::FontFaceHandle l_u64Handle) override;
    int GetStringWidth(Rml::FontFaceHandle l_u64Handle, Rml::StringView l_oString, const Rml::TextShapingContext& l_oCtx,
                       Rml::Character l_ePriorCharacter) override;
    int GenerateString(Rml::RenderManager& l_oRenderManager, Rml::FontFaceHandle l_u64Face, Rml::FontEffectsHandle l_u64Effects,
                       Rml::StringView l_oString, Rml::Vector2f l_oPosition, Rml::ColourbPremultiplied l_oColour, float l_fOpacity,
                       const Rml::TextShapingContext& l_oCtx, Rml::TexturedMeshList& l_vMeshList) override;
    int GetVersion(Rml::FontFaceHandle) override { return m_iVersion; }
    void ReleaseFontResources() override { f_ClearCaches(); }

private:
    struct sFace {
        std::string m_strFamily;          // as asked by the RCSS ("toms", "rmlui-debugger-font")
        bool m_bItalic = false;
        int m_iWeight = 400, m_iSize = 16;
        std::string m_strCss;             // canvas ctx.font value
        Rml::FontMetrics m_oMetrics{};
    };
    struct sPageTexture {             // one page of the atlas on the GPU
        Rml::TextureHandle m_u64Handle = 0;   // the render interface's: bgfx index + 1
        Rml::CallbackTextureSource m_oSource;
    };
    void f_UpdateFace(sFace& l_oF);        // css + metrics for the current language
    void f_ClearCaches();              // drop every drawn character; RmlUi regenerates (version++)
    void f_AddPage();                  // the texture of the atlas's next page
    const toms::sGlyphSpot& f_Glyph(const sFace& l_oF, const std::string& l_strText, float l_fLetterSpacing, bool l_bRtl);
    float f_Measure(const sFace& l_oF, const std::string& l_strS, float l_fLetterSpacing);

    std::vector<sFace> m_vFaces;        // FontFaceHandle = index + 1
    toms::cGlyphAtlas m_oAtlas{1024, 32u * 1024 * 1024};   // where each character is; over about 32 MB they are drawn again
    std::vector<sPageTexture> m_vPages;                    // the same pages, as textures
    std::set<Rml::TextureHandle>* m_pPageHandles = nullptr;
    std::vector<int> m_vEnds;          // toms_text_layout's answer, kept to reuse its memory
    std::vector<float> m_vPens;
    std::unordered_map<std::string, float> m_mapWidths;
    std::string m_strLang = "zh-TW", m_strCssFonts;
    float m_fScale = 1.0f;
    int m_iVersion = 1;
};

}  // namespace toms::next
