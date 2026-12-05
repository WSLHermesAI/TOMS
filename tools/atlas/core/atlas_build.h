// atlas_build.h -- turns a Project into atlas pages + regions (what every exporter writes).
#pragma once
#include "atlas_project.h"

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace atlas {

struct sDiagnostic {
    enum eLevel { Info, Warning, Error } m_eLevel = Warning;
    std::string m_strSprite;     // may be empty
    std::string m_strMessage;
};

// One named rectangle in the atlas. Coordinates are pixels, origin top-left, y down.
struct sRegion {
    std::string m_strName;
    int m_iPage = 0;
    sIRect m_oFrame;             // where the pixels are in the page
    int m_iOffsetX = 0, m_iOffsetY = 0;   // where frame's top-left sits inside the original image
    int m_iOrigW = 0, m_iOrigH = 0;       // original (untrimmed) size
    float m_arrPivot[2] = {0.5f, 0.5f};
    bool m_bHasSplit = false;
    int m_arrSplit[4] = {0, 0, 0, 0};    // left, right, top, bottom
    std::vector<std::string> m_vTags;
    // Child sprite (no pixels of its own): parent + rect in the parent's original pixels.
    bool m_bChild = false;
    std::string m_strParent;
    sIRect m_oLocal;
    bool m_bBaked = false;      // child with its own copy of the pixels (packed separately)
    std::string m_strAliasOf;     // dedupe: same pixels as this region (frame is shared)
    std::string m_strSourceFile;  // image sprites: the PNG it came from

    bool f_Trimmed() const { return m_iOffsetX != 0 || m_iOffsetY != 0 || m_oFrame.m_iW != m_iOrigW || m_oFrame.m_iH != m_iOrigH; }
};

struct sPage {
    std::string m_strFile;        // image file name, e.g. "game.png", "game_1.png"
    sImage m_oImage;
};

struct sBuildResult {
    std::string m_strName;        // output base name
    sSettings m_oSettings;
    std::vector<sPage> m_vPages;
    std::vector<sRegion> m_vRegions;          // sorted by name
    std::vector<sAnimation> m_vAnimations;
    std::vector<sDiagnostic> m_vDiagnostics;

    bool f_Ok() const;
    const sRegion* f_Find(const std::string& l_strName) const;
    int f_ErrorCount() const;
    int f_WarningCount() const;
};

// Where images come from. The default reads files; the editor caches decoded images, the web
// build reads from its in-memory file system.
struct sImageSource {
    std::function<bool(const std::string& l_strPath, sImage& l_oOut, std::string* l_pErr)> m_fnLoad;
    std::function<bool(const std::string& l_strPath)> m_fnExists;
    // PNG paths below dir (absolute or project-resolved), '/' separators, sorted.
    std::function<std::vector<std::string>(const std::string& l_strDir, bool l_bRecursive)> m_fnListPngs;
};
sImageSource f_FileImageSource();
// Same as fileImageSource() but keeps decoded images and reuses them while the file's size and
// modification time are unchanged (the editor rebuilds after every edit).
sImageSource f_CachedImageSource(std::shared_ptr<void>& l_spCacheHolder);

// A sprite as the build sees it after merging scanned folders with the explicit entries.
struct sResolvedSprite {
    sSpriteDef m_oDef;           // merged settings
    std::string m_strFile;        // resolved image path (folder projects; empty for a child)
    ImagePtr m_spImage;          // embedded projects: the pixels
    bool m_bScanned = false;    // came from a source folder or the embedded images (named by them)
};
std::vector<sResolvedSprite> f_ResolveSprites(const sProject& l_oP, const sImageSource& l_oSrc,
                                           std::vector<sDiagnostic>* l_pDiags = nullptr);

struct sBuildOptions {
    std::string m_strVariant;     // empty = the base art
    bool m_bComposite = true;   // false: layout only (no page pixels), for fast previews
};

sBuildResult f_Build(const sProject& l_oP, const sImageSource& l_oSrc, const sBuildOptions& l_oOpt = {});
inline sBuildResult f_Build(const sProject& l_oP, const sBuildOptions& l_oOpt = {}) { return f_Build(l_oP, f_FileImageSource(), l_oOpt); }

std::string f_FormatDiagnostic(const sDiagnostic& l_oD);

}  // namespace atlas
