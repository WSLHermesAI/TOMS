// preview_state.h -- the developer previews: toms_game --anim / --fx / --mesh-test, a clip, an effect or a mesh over
// the game (cGame::m_oPreviews). One of cGame's state groups (docs/project/14_GAME_NODES.md §8).
#pragma once

#include "render_iface.h"     // sMeshVertex
#include "resource_types.h"   // toms::res::cAnimRes, cParticleRes
#include "anim_player.h"      // toms::anim::cAnimPlayer, cCharacterRig, sDrawList
#include "anim_clip.h"        // toms::anim::sClip, sNodePose
#include "particle_fx.h"      // toms::fx::cEffectInstance

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace toms {

struct sPreviewState {
    // playPreviewAnim (toms_game --anim=<file>#<clip>)
    std::shared_ptr<res::cAnimRes> m_spPreviewAnim;   // its atlases come with it
    std::string m_strPreviewClip;
    std::string m_strPreviewCharacter;                // setPreviewCharacter
    std::string m_strPreviewHeldFile;                 // setPreviewHeld
    std::shared_ptr<res::cAnimRes> m_spPreviewHeld;   // its clips
    std::string m_strPreviewHeldFarFile;              // an .animset's far-hand weapon
    std::shared_ptr<res::cAnimRes> m_spPreviewHeldFar;
    std::vector<std::string> m_vPreviewSeq;           // --anim=<file>#a,b,c: the clips in turn (one: that clip, looping)
    size_t m_nPreviewSeq = 0;                         // the one playing
    int m_iPreviewSeqMs = 0;                          // how long it has played
    bool m_bPreviewSet = false;                       // an .animset: drawn big, on the right (clear of the title's menu)
    float m_fPreviewSetScale = 0;                     // its size, from its first frame (0: not yet)
    anim::cCharacterRig m_oPreviewRig;               // the preview clip with the held clip at its hand
    anim::sClip m_oPreviewFitted;                    // the preview clip fitted to the preview character
    int m_iPreviewAnimVer = -1;                      // the preview anim's version when the clip was started
    anim::cAnimPlayer m_oPreviewPlayer;
    int m_iPreviewCrowdN = 0;                        // setPreviewCrowd
    std::vector<anim::cAnimPlayer> m_vPreviewCrowd;
    double m_dPreviewDrawMs = 0;
    std::vector<anim::sNodePose> m_vPreviewPoses;   // per-frame scratch
    anim::sDrawList m_oPreviewDraws;
    std::vector<std::string> m_vPreviewMissing;     // sprites already reported missing
    // playPreviewMesh (--mesh-test=<sprite>)
    std::string m_strPreviewMeshSprite;
    double m_dPreviewMeshMs = 0;
    std::vector<sMeshVertex> m_vPreviewMeshVerts;   // per-frame scratch
    std::vector<uint16_t> m_vPreviewMeshIdx;
    // playPreviewFx (--fx=<file>#<effect>)
    std::shared_ptr<res::cParticleRes> m_spPreviewFxFile;   // its atlases come with it
    std::string m_strPreviewFxName;
    int m_iPreviewFxVer = -1;
    fx::cEffectInstance m_oPreviewFx;
    float m_fPreviewFxIdle = 0;                     // seconds since a one-shot effect finished
};

}  // namespace toms
