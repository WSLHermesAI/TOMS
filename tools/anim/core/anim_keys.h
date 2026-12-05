// anim_keys.h -- channel-generic key editing on toms::anim nodes, for the anim editor (no Qt).
//
// The runtime (src/core/engine/anim_clip.h) stores one typed key vector per channel. The editor
// works on "channels" and "key times" generically: Value carries any channel's value (pos / rot /
// scale in xyz, color in xyzw, sprite/event in s, visible in b, deform in d). Key times are compared with
// kTimeEps, so 0.3 typed into a spin box finds the key at 0.3f.
#pragma once
#include "anim_clip.h"

#include <functional>
#include <string>
#include <vector>

namespace animed {

using toms::anim::sEase;
using toms::anim::sNode;

// Deform: the lattice's offsets (anim_clip.h; docs/engine/16_MESH_ANIMATION.md). Fx: an effect's four params; Trail: the
// afterimages' strength in v.x (docs/engine/18_NODE_EFFECTS.md). Interpolated (eased) but not one of kInterpolated:
// "key all channels together" keys the transform and colour only.
enum class eChannel { Pos, Rot, Scale, Color, Sprite, Visible, Event, Deform, Fx, Trail };
constexpr int g_iChannelCount = 10;
constexpr eChannel g_arrAllChannels[g_iChannelCount] = {eChannel::Pos,    eChannel::Rot,     eChannel::Scale, eChannel::Color,
                                                 eChannel::Sprite, eChannel::Visible, eChannel::Event, eChannel::Deform,
                                                 eChannel::Fx,     eChannel::Trail};
constexpr eChannel g_arrInterpolated[4] = {eChannel::Pos, eChannel::Rot, eChannel::Scale, eChannel::Color};

constexpr float g_fTimeEps = 1e-4f;
inline bool f_SameTime(float l_fA, float l_fB) { return (l_fA > l_fB ? l_fA - l_fB : l_fB - l_fA) < g_fTimeEps; }

bool f_IsInterpolated(eChannel l_eC);
const char* f_ChannelName(eChannel l_eC);   // "pos", "rot", ... (the .anim track names)

struct sValue {
    glm::vec4 m_v4V{0, 0, 0, 0};
    std::string m_strS;
    bool m_bB = false;
    toms::anim::Deform m_mapD;   // the lattice points that move ("5: 0, -2; 6: 0, -2" as text)
};

// ---- reading ----
int f_KeyCount(const sNode& l_oN, eChannel l_eC);
std::vector<float> f_KeyTimes(const sNode& l_oN, eChannel l_eC);
// Every key time over the node's channels (merged within kTimeEps), ascending.
std::vector<float> f_UnionKeyTimes(const sNode& l_oN);
bool f_HasKeyAt(const sNode& l_oN, eChannel l_eC, float l_fT);
bool f_KeyAt(const sNode& l_oN, eChannel l_eC, float l_fT, sValue& l_oOut);   // the key's value, exactly at t
sValue f_ValueAt(const sNode& l_oN, eChannel l_eC, float l_fT);            // sampled (event: the key at t or "")
sValue f_RestValue(const sNode& l_oN, eChannel l_eC);                   // event: ""
// The ease of the key at t / of the last key at or before t (the segment t is in). False when
// the channel is stepped or has no such key.
bool f_EaseAt(const sNode& l_oN, eChannel l_eC, float l_fT, sEase& l_oOut);
bool f_EaseAtOrBefore(const sNode& l_oN, eChannel l_eC, float l_fT, sEase& l_oOut, float* l_pKeyTime = nullptr);
// Pairs of keys of one channel closer than kTimeEps (the runtime would never reach the second).
int f_OverlappingKeys(const sNode& l_oN, eChannel l_eC);

// ---- writing ----
// Inserts a key or updates the one at t (keeping its ease); keys stay sorted.
void f_SetKey(sNode& l_oN, eChannel l_eC, float l_fT, const sValue& l_oV);
bool f_RemoveKey(sNode& l_oN, eChannel l_eC, float l_fT);
void f_SetRest(sNode& l_oN, eChannel l_eC, const sValue& l_oV);   // event: ignored
bool f_SetEase(sNode& l_oN, eChannel l_eC, float l_fT, const sEase& l_oE);   // the key at t; false if none
// Moves the keys of every channel at times from[i] to to[i] (all at once, so rows can swap
// past each other). Fails without changing anything when a moved key would land on a key of
// the same channel that is not moved, two moved keys collide, or a time is negative; `conflict`
// then names the channel and time.
bool f_MoveKeyTimes(sNode& l_oN, const std::vector<float>& l_vFrom, const std::vector<float>& l_vTo, std::string* l_pConflict);
// Multiplies every key time of the node (and with `recursive` its subtree) by `factor`.
void f_ScaleKeyTimes(sNode& l_oN, float l_fFactor, bool l_bRecursive);

// ---- text (the key list's cells) ----
std::string f_FormatValue(eChannel l_eC, const sValue& l_oV);
bool f_ParseValue(eChannel l_eC, const std::string& l_strText, sValue& l_oOut, std::string* l_pErr);
std::string f_FormatEase(const sEase& l_oE);           // a name, or "bezier(x1, y1, x2, y2)"
bool f_ParseEaseText(const std::string& l_strText, sEase& l_oOut);

// ---- tree ----
// A node by child-index path from the clip root (empty = the root); nullptr when out of range.
const sNode* f_NodeAt(const sNode& l_oRoot, const std::vector<int>& l_vPath);
sNode* f_NodeAt(sNode& l_oRoot, const std::vector<int>& l_vPath);
bool f_FindPath(const sNode& l_oRoot, const sNode* l_pTarget, std::vector<int>& l_vPath);   // by address
void f_CollectNames(const sNode& l_oRoot, std::vector<std::string>& l_vOut);
std::string f_UniqueNodeName(const sNode& l_oRoot, const std::string& l_strBase);
// A copied node (Edit > Copy): {"toms": "anim-node", "version": 3, "node": {...}}, the .anim's node format.
std::string f_NodeClipboardText(const sNode& l_oN);
// The node of a copied text; false when it is not one (other text on the clipboard).
bool f_NodeFromClipboardText(const std::string& l_strText, sNode& l_oOut, std::string* l_pErr = nullptr);
// Makes a subtree about to be put into the clip `root` fit it: every node whose name the clip (or an earlier node of
// the subtree) already has gets name_2, name_3, ...; a skin inside the subtree that names a renamed node is pointed at
// the new name, so a copied rig bends with its own bones. Returns how many nodes were renamed.
int f_RenameForPaste(const sNode& l_oRoot, sNode& l_oPasted);
// A skin's bones that are nodes of the clip but not inside the skinned node (not it, not under it): moving the node
// does not carry them, so its mesh slides off them. Names in the skin's order.
std::vector<std::string> f_BonesOutside(const sNode& l_oRoot, const sNode& l_oSkinned);

// ---- sprite references (anim_clip.h SpriteRef: "atlas:name" or a bare "name") ----
// Every non-empty sprite reference of the node and its subtree: rest sprites and sprite keys.
void f_CollectSpriteRefs(const sNode& l_oRoot, std::vector<std::string>& l_vOut);
// Replaces each non-empty reference r of the subtree with f(r); returns how many changed.
int f_RewriteSpriteRefs(sNode& l_oRoot, const std::function<std::string(const std::string&)>& l_fnF);

}  // namespace animed
