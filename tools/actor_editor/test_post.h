// test_post.h -- the simple object a weapon is tried on: a wooden post with a ball on top, one metre tall at scale 1. Made in code.
#pragma once
#include "gltf_model.h"

#include <memory>

namespace toms::next {

std::shared_ptr<const gltf::sModel> f_MakeTestPost();

}  // namespace toms::next
