// gltf_clip_import.h -- animations from another file, put into an open model (gltf_viewer; docs/engine/08_GLTF.md §4). The
// game keeps a fighter's clips apart from its model (docs/engine/29_3D_HERO.md): here the two are joined as the game joins
// them, by the bones' names (f_ClipsFor).
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace toms::gltf {

struct sModel;

// What a model got from another file. One file at a time: importing the next one takes the last one's clips away.
struct sClipImport {
    std::string m_strFile;       // empty: nothing imported
    size_t m_nOwn = 0;           // the model's own animations stand before the imported ones
};

// Puts the file's animations behind the model's own. False when the file does not load, has no animation, or moves no bone
// this model has: the model is as it was. said: what happened, or why not, for the user.
bool f_ImportClips(const std::string& l_strFile, sModel& l_oModel, sClipImport& l_oImport, std::string& l_strSaid);

// Animations and nothing to draw: such a file is imported into the open model, not opened in its place.
bool f_HoldsOnlyClips(const sModel& l_oModel);
bool f_HoldsOnlyClips(const std::string& l_strFile);   // from the file's list of contents alone, so a big model costs little

// The clip files the game plays on this model (data/actors3d.json beside its assets/media): one for a boss, one a weapon for
// the hero, none for a model the game does not know.
std::vector<std::string> f_ClipFilesFor(const std::string& l_strModelFile);

}  // namespace toms::gltf
