// battle_data.cpp -- see battle_data.h.
#include "battle_data.h"
#include "bed_text.h"

#include <QDir>

#include <string>

namespace bed {

cBattleData::cBattleData(const QString& l_oDataDir, const QString& l_oFxFile, const sHooks& l_oHooks)
    : m_oDataDir(l_oDataDir), m_oFxFile(l_oFxFile), m_oHooks(l_oHooks) {}

bool cBattleData::f_HasMonster(const QString& l_oId) const { return !l_oId.isEmpty() && m_jEnemies.contains(f_Ss(l_oId)); }
ojson cBattleData::f_Monster(const QString& l_oId) const { return f_HasMonster(l_oId) ? m_jEnemies[f_Ss(l_oId)] : ojson::object(); }

bool cBattleData::f_Load() {
    bool l_bOk = f_Parse(f_ReadText(QDir(m_oDataDir).filePath(QStringLiteral("enemies.json"))), m_jEnemies) && m_jEnemies.is_object();
    if (!l_bOk) { m_jEnemies = ojson::object(); m_oHooks.m_fnWarn(tr("enemies.json"), tr("data/enemies.json could not be read.")); }
    if (!f_Parse(f_ReadText(QDir(m_oDataDir).filePath(QStringLiteral("weapon_play.json"))), m_jWeaponPlay) || !m_jWeaponPlay.is_object()) {
        m_jWeaponPlay = ojson::object();
        m_oHooks.m_fnWarn(tr("weapon_play.json"), tr("data/weapon_play.json could not be read."));
        l_bOk = false;
    }
    ojson l_jStats;
    m_oAttrIds.clear();
    if (f_Parse(f_ReadText(QDir(m_oDataDir).filePath(QStringLiteral("stats.json"))), l_jStats) && l_jStats.contains("attributes"))
        for (const auto& l_jA : l_jStats["attributes"])
            if (l_jA.contains("id")) m_oAttrIds << f_Qs(l_jA["id"].get<std::string>());
    ojson l_jFx;
    m_oEffects.clear();
    if (f_Parse(f_ReadText(m_oFxFile), l_jFx) && l_jFx.contains("effects"))
        for (const auto& l_jE : l_jFx["effects"])
            if (l_jE.contains("name")) m_oEffects << f_Qs(l_jE["name"].get<std::string>());
    m_bMonstersDirty = m_bWeaponsDirty = false;
    return l_bOk;
}

bool cBattleData::f_SaveMonsters() {
    const QString l_oPath = QDir(m_oDataDir).filePath(QStringLiteral("enemies.json"));
    if (!f_WriteText(l_oPath, f_Qs(f_DumpCompact(m_jEnemies)))) { m_oHooks.m_fnWarn(tr("Save"), tr("Could not write %1").arg(l_oPath)); return false; }
    m_bMonstersDirty = false;
    m_oHooks.m_fnSay(tr("Saved data/enemies.json"));
    return true;
}

bool cBattleData::f_SaveWeapons() {
    const QString l_oPath = QDir(m_oDataDir).filePath(QStringLiteral("weapon_play.json"));
    if (!f_WriteText(l_oPath, f_Qs(m_jWeaponPlay.dump(2, ' ', false) + "\n"))) { m_oHooks.m_fnWarn(tr("Save"), tr("Could not write %1").arg(l_oPath)); return false; }
    m_bWeaponsDirty = false;
    m_oHooks.m_fnSay(tr("Saved data/weapon_play.json (the next battle uses it)"));
    return true;
}

}  // namespace bed
