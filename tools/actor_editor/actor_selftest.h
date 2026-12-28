// actor_selftest.h -- the actor editor's hidden runs: its self-test and its pictures.
#pragma once
#include <QString>

#include <string>

namespace toms::next {
class cActorEditor;
class cActorWindow;

int f_SelfTest(cActorWindow& l_oW, cActorEditor& l_oEd);           // 0: ok
int f_Screenshot(cActorWindow& l_oW, cActorEditor& l_oEd, const QString& l_oFile, float l_fMs, bool l_bUi);
int f_Pictures(cActorWindow& l_oW, cActorEditor& l_oEd, const QString& l_oFolder, const std::string& l_strClip);   // six of each clip

}  // namespace toms::next
