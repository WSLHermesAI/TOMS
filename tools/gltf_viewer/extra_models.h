// extra_models.h -- the models the glTF viewer shows beside the active one, to compare them (docs/engine/08_GLTF.md
// "The viewer"). All of them stand in one row on the same floor. The viewer holds the active model, always at the origin,
// and its tools (the tree, the handles, the animations) work on it; this class holds the others. A click on another one
// trades places (f_Swap): the row keeps its order, so nothing moves on the screen.
#pragma once
#include "gltf_clip_import.h"
#include "gltf_renderer.h"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace toms {

// A node's own place, set by hand: it replaces the animation's.
struct sNodeEdit {
    glm::vec3 m_v3T{0.0f}, m_v3S{1.0f};
    glm::quat m_qR{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 m_v3Euler{0.0f};                // degrees, what the inspector shows (kept, so it does not flip)
};

// One open model and what was done to it.
struct sOpenModel {
    std::string m_strPath;
    std::unique_ptr<gltf::sModel> m_upModel;  // m_oPose points at it: it must not move
    gltf::cPose m_oPose;
    std::shared_ptr<next::cGltfRenderer::sGpuModel> m_spGpu;
    std::vector<char> m_vPlaying;                             // per animation
    gltf::sClipImport m_oImport;                              // the animations it got from another file
    std::map<std::pair<int, int>, float> m_mapManualWeights;  // (node, target) -> weight set by a slider
    std::map<int, sNodeEdit> m_mapEdits;
    glm::vec3 m_v3Min{-1.0f}, m_v3Max{1.0f};                  // its own box, over its animation
};

// The pose at a time: every playing animation, then the morph sliders, then the edited nodes.
void f_PoseModel(gltf::cPose& l_oPose, const gltf::sModel& l_oModel, const std::vector<char>& l_vPlaying,
                 const std::map<std::pair<int, int>, float>& l_mapWeights, const std::map<int, sNodeEdit>& l_mapEdits, double l_dTime);

class cExtraModels {
public:
    static constexpr int m_iActiveModel = -1; // "the viewer's own model", where an index of one of these is asked for

    // What the user did in the panel's list, for the viewer to answer.
    struct sPanelEvent {
        bool m_bLayoutChanged = false;        // a model left or was scaled: lay out and frame the scene again
        bool m_bLookAt = false;               // bring the camera to this box
        glm::vec3 m_v3Min{0.0f}, m_v3Max{0.0f};
    };
    // A model's place while another one is active: a point p of it is at p x m_fScale + m_v3Offset.
    struct sPlace {
        glm::vec3 m_v3Offset{0.0f};
        float m_fScale = 1.0f;
    };
    struct sPick {
        int m_iModel = m_iActiveModel, m_iNode = -1;
    };

    // Loads one more model, at the row's right end. False (and why) when the file does not load; the others stay.
    bool f_Add(const std::string& l_strFile, next::cGltfRenderer& l_oRenderer, std::string& l_strError);
    void f_Clear();                           // also frees their GPU buffers: call it before bgfx stops
    bool f_Empty() const { return m_vItems.empty(); }

    // Stands them left and right of the active model's box, and grows the box to hold them all.
    void f_Layout(glm::vec3& l_v3Min, glm::vec3& l_v3Max);
    void f_Draw(next::cGltfRenderer& l_oRenderer, double l_dTime);
    // The list, in the row's order: look at one, show it or not, remove it.
    sPanelEvent f_Panel(const std::string& l_strActiveFile, size_t l_nActiveTriangles, const glm::vec3& l_v3ActiveMin, const glm::vec3& l_v3ActiveMax);

    // The row, left to right: which model stands at each place (m_iActiveModel or an index of these).
    std::vector<int> f_Row() const;
    const sOpenModel& operator[](int l_iModel) const { return m_vItems[(size_t)l_iModel].m_oModel; }
    // The node a ray meets first, of every shown model. Asked again where the selected node is hit: the next node behind
    // it in the active model (a see-through volume over a mesh, a parent over its child).
    sPick f_Pick(const gltf::sModel& l_oActive, const gltf::cPose& l_oActivePose, int l_iSelected, const glm::vec3& l_v3Origin, const glm::vec3& l_v3Dir) const;
    // Trades the active model (l_oActive) for one of these; returns where that one stood. Lay out again after it.
    sPlace f_Swap(int l_iModel, sOpenModel& l_oActive);

private:
    struct sItem {
        sOpenModel m_oModel;
        sPlace m_oPlace;
        bool m_bShown = true;
    };
    std::vector<sItem> m_vItems;
    int m_iActiveAt = 0;                      // the active model's place in the row (0: left of all of these)
    bool m_bSameHeight = false;               // each scaled to the active model's height
};

}  // namespace toms
