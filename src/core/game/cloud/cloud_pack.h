// cloud_pack.h -- a slot as one file for the cloud (docs/gameplay/59 §3), its print, and what to do when the two sides differ.
// One file a slot, so a save half sent is never used. Nothing here touches the disk or the network.
#pragma once
#include "save_store.h"

#include <string>

namespace toms {

// The same save, the same print, on every device: what it holds and its play time (not its save numbers, which each device counts itself)
std::string f_PrintOf(const sStoredSave& l_oSave);
std::string f_PackSave(const sStoredSave& l_oSave);
bool f_UnpackSave(const std::string& l_strText, sStoredSave& l_oOut);   // false: damaged, or another format

enum class eCloudStep { Nothing, Upload, Download, Ask };
// The prints of this device's save, the cloud's, and the one both had when they were last the same ("": none).
eCloudStep f_CloudStep(const std::string& l_strHere, const std::string& l_strCloud, const std::string& l_strBase);

}  // namespace toms
