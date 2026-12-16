// battle_data.h -- what the battle editor edits (bed_window.h): the game's enemies.json and weapon_play.json as they stand
// here, saved or not, and the lists the forms need. The window makes it once; its tabs read it and change it.
#pragma once
#include "bed_logic.h"   // bed::ojson

#include <QCoreApplication>   // Q_DECLARE_TR_FUNCTIONS
#include <QString>
#include <QStringList>

#include <functional>

namespace bed {

// How a part of the window speaks to the person: the window gives its own status line and message boxes.
struct sHooks {
    std::function<void(const QString&)> m_fnSay;                  // the status line
    std::function<void(const QString&, const QString&)> m_fnWarn;  // a title and a text
    std::function<bool(const QString&, const QString&)> m_fnAsk;   // yes: true
};

class cBattleData {
    Q_DECLARE_TR_FUNCTIONS(cBattleData)
public:
    cBattleData(const QString& l_oDataDir, const QString& l_oFxFile, const sHooks& l_oHooks);
    bool f_Load();           // the files again: changes not saved are dropped
    bool f_SaveMonsters();   // data/enemies.json
    bool f_SaveWeapons();    // data/weapon_play.json

    QString f_Dir() const { return m_oDataDir; }
    bool f_HasMonster(const QString& l_oId) const;
    ojson f_Monster(const QString& l_oId) const;   // {} when there is none

    ojson m_jEnemies, m_jWeaponPlay;
    QStringList m_oEffects;                // battle.particle's effect names (a setting naming another is shown red)
    QStringList m_oAttrIds;                // stats.json attributes
    QString m_oMonster;                    // the monster the Monster and Events tabs show ("": none)
    bool m_bMonstersDirty = false, m_bWeaponsDirty = false;

private:
    QString m_oDataDir, m_oFxFile;
    sHooks m_oHooks;
};

}  // namespace bed
