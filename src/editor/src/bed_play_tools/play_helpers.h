// play_helpers.h -- small helpers of the auto-play tabs: a run's JSON value as text, a table cell that is only read.
// Private to bed_play_tools/.
#pragma once
#include <QString>
#include <QTableWidgetItem>

#include <json.hpp>
#include <string>

namespace bed {

inline QString f_Q(const std::string& l_strS) { return QString::fromStdString(l_strS); }
// a value of a run's JSON as text ("" when it lacks it)
inline QString f_Val(const nlohmann::json& l_jJ, const char* l_pszKey, int l_iDecimals = 0) {
    if (!l_jJ.is_object() || !l_jJ.contains(l_pszKey)) return QString();
    const nlohmann::json& l_jV = l_jJ[l_pszKey];
    if (l_jV.is_string()) return f_Q(l_jV.get<std::string>());
    if (l_jV.is_number_float() && l_iDecimals > 0) return QString::number(l_jV.get<double>(), 'f', l_iDecimals);
    if (l_jV.is_number()) return QString::number(l_jV.get<double>());
    if (l_jV.is_boolean()) return l_jV.get<bool>() ? QStringLiteral("yes") : QStringLiteral("no");
    return f_Q(l_jV.dump());
}
inline QTableWidgetItem* f_Cell(const QString& l_oText) {
    auto* l_pI = new QTableWidgetItem(l_oText);
    l_pI->setFlags(l_pI->flags() & ~Qt::ItemIsEditable);
    return l_pI;
}

}  // namespace bed
