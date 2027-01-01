$input v_worldPos, v_normal, v_tangent, v_texcoord0, v_color0

// What looks real (docs/engine/34_REALISTIC_ART.md): fs_mesh.sh with wet ground, water and living skin. Only the materials and figures
// that ask for it are drawn with this one: it costs about twice as much a pixel.
#define TOMS_LITE 0
#define TOMS_RICH 1
#include "fs_mesh.sh"
