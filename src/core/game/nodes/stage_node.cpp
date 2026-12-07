// stage_node.cpp -- see stage_node.h (docs/project/14_GAME_NODES.md).
#include "stage_node.h"

#include "game_names.h"   // toms::node

namespace toms {

cStageNode::cStageNode() : cGameNode(node::g_pszStage, eNodeKeep::Keep) {}

}  // namespace toms
