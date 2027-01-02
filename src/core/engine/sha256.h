// sha256.h -- the SHA-256 of some bytes (FIPS 180-4) as its 32 raw bytes, and base64 as a URL takes it: what a sign-in with
// Google needs (cloud/google_drive.h; docs/gameplay/59). Written from the specification, so every platform has it.
#pragma once
#include <string>

namespace toms {

std::string f_Sha256(const std::string& l_strBytes);
std::string f_Base64Url(const std::string& l_strBytes);   // - and _ for + and /, no = at the end
bool f_FromBase64Url(const std::string& l_strText, std::string& l_strOut);

}  // namespace toms
