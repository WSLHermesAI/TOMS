// toms_pch.h -- what is read before each of our C++ files on Windows and the web, compiled once (src/core/engine/CMakeLists.txt
// toms_shared_pch; docs/project/17_BUILD_SPEED.md). Never include it by hand, and put no header of the project in it: a
// change of one would compile everything again. The Android build does not have it: a file includes what it uses.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <atomic>
#include <future>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
#include <json.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
