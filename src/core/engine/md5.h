// md5.h -- the MD5 of some bytes, as 32 lower-case hex digits (RFC 1321).
//
// For the web download's file list (docs/engine/26_WEB_DOWNLOAD_ON_DEMAND.md §4.1): each file's md5 tells a stored
// copy from a changed one, and checks a download. Not for security: MD5 is broken for that, and nothing here needs it.
// The browser has no MD5 of its own (its crypto API has SHA only), so the game computes it.
#pragma once
#include <cstddef>
#include <string>

namespace toms {

std::string f_Md5Hex(const void* l_pData, size_t l_nBytes);
inline std::string f_Md5Hex(const std::string& l_strBytes) { return f_Md5Hex(l_strBytes.data(), l_strBytes.size()); }

}  // namespace toms
