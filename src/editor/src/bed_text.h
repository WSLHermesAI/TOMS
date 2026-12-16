// bed_text.h -- the battle editor's small text and file helpers: std::string and QString, a file's text, a JSON text.
#pragma once
#include "bed_logic.h"   // bed::ojson

#include <QString>

#include <string>

namespace bed {

inline QString f_Qs(const std::string& l_strS) { return QString::fromStdString(l_strS); }
inline std::string f_Ss(const QString& l_oS) { return l_oS.toStdString(); }

QString f_ReadText(const QString& l_oPath);                         // "" when it cannot be read
bool f_WriteText(const QString& l_oPath, const QString& l_oText);   // as UTF-8
bool f_Parse(const QString& l_oText, ojson& l_jOut);                // false: not JSON

}  // namespace bed
