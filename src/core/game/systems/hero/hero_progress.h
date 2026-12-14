// hero_progress.h -- the hero's progress as one object (docs/project/14 §9): EXP and levels, each weapon's EXP, the
// attributes with worn gear, the effective HP / ATK / DEF, the attack bar's numbers, the gear owned and worn. Made once by
// the game and handed the player, the run, the content tables and the gear; the battle, the floor, the story and the menus
// are handed this object. It tells the game through the bus: sProgressChanged (save), sNotify ("Level up!").
#pragma once

#include "game_types.h"   // the game's types (everything game.h knew before cGame)

namespace toms {

class cHeroProgress {
public:
    // The data it works on, owned by the game (or its nodes): handed in once, when the game makes it.
    struct sData {
        toms::cPlayerStats& m_oStats;
        sPlayer& m_oPl;
        toms::cEventBus& m_oBus;
        toms::cLocale& m_oLocale;
        toms::cOwnedGear& m_oGear;
        toms::sGameContent& m_oData;
        toms::sBattleTuning& m_oTuning;
        toms::cWeaponLevels& m_oWeaponLevels;
        sCombatState& m_oCs;
        toms::sMenuState& m_oMenuState;
        toms::sMetaSaveData& m_oMeta;
        toms::cRunStoryState& m_oRun;
    };
    explicit cHeroProgress(const sData& l_oD)
        : m_oStats(l_oD.m_oStats), m_oPl(l_oD.m_oPl), m_oBus(l_oD.m_oBus), m_oLocale(l_oD.m_oLocale), m_oGear(l_oD.m_oGear), m_oData(l_oD.m_oData), m_oTuning(l_oD.m_oTuning), m_oWeaponLevels(l_oD.m_oWeaponLevels), m_oCs(l_oD.m_oCs), m_oMenuState(l_oD.m_oMenuState), m_oMeta(l_oD.m_oMeta), m_oRun(l_oD.m_oRun) {}

    // The player's attribute `id` (data/stats.json) with worn equipment included.
    int f_AttrValue(const std::string& l_strId) const;
    // Weapon levels (docs/gameplay/07 phase 1): the equipped weapon's key in weapon_play.json ("unarmed" for none), its level
    // from the wins with it, and its play settings.
    float f_ComboCharge() const;
    // The atk/def combat actually uses once equipment AND skills both stack (see game_combat.cpp's
    // three call sites) -- exposed read-only so the UI (or a verification probe) can show/check the
    // real number instead of just the base Player stat, which never itself changes for either layer.
    // M8: after at least one rebirth (cycleIndex > 1), a tier>=1 skill's own bonus applies at half
    // effect (STORY_BIBLE.md §8) -- see applySkillEffects's own comment for the root-node carve-out.
    // INT (data/stats.json "skillPower") adds to what skills give, on top of the rebirth halving.
    float f_SkillEffectScale() const { return (m_oMeta.m_iCycleIndex > 1 ? m_oData.m_oCyclesConfig.m_fSkillEffectScale : 1.0f) * (1.0f + f_AttrEffect("skillPower") / 100.0f); }
    // Base + equipment + skills + attributes (data/stats.json effects "atk" / "def", rounded down).
    int f_EffectiveAtk() const { int l_iA=m_oPl.m_iAtk,l_iD=m_oPl.m_iDef; toms::f_ApplyEquipmentStats(m_oGear.f_Equipped(),m_oData.m_mapEquipmentDefs,l_iA,l_iD); toms::f_ApplySkillEffects(m_oData.m_mapSkillDefs, m_oRun.f_SkillsOwned(), l_iA, l_iD, f_SkillEffectScale()); return l_iA + (int)std::floor(f_AttrEffect("atk")); }
    int f_EffectiveDef() const { int l_iA=m_oPl.m_iAtk,l_iD=m_oPl.m_iDef; toms::f_ApplyEquipmentStats(m_oGear.f_Equipped(),m_oData.m_mapEquipmentDefs,l_iA,l_iD); toms::f_ApplySkillEffects(m_oData.m_mapSkillDefs, m_oRun.f_SkillsOwned(), l_iA, l_iD, f_SkillEffectScale()); return l_iD + (int)std::floor(f_AttrEffect("def")); }
    // P3 (docs/gameplay/03_PLAYER_MENU.md section 12): what the attributes do. attrEffect(stat) sums, over every attribute,
    // (its value - its base) * per for the effects naming `stat`; so a Lv 1 character with no bonuses gets 0.
    float f_AttrEffect(const std::string& l_strStat) const;
    int f_EffectiveMaxHp() const { return std::max(1, m_oPl.m_iMaxhp + (int)std::floor(f_AttrEffect("maxhp"))); }
    toms::sPowerBarParams f_AttackBarParams() const;
    int f_BarCooldownMs() const;
    // data/items.json lookups. txt(): a text.json key (the all-item file's name/desc) or an inline
    // {lang: text} object, in the current language.
    bool f_IsGearType(const std::string& l_strType) const { return l_strType == "weapon" || l_strType == "armor" || l_strType == "talent"; }
    // Adds a weapon / armor / talent to the owned gear; equip = also wear it.
    void f_OwnGear(const std::string& l_strId, bool l_bEquip);
    void f_EquipGear(const std::string& l_strId);
    // EXP, with as many level-ups as it pays for (data/stats.json "levelUp").
    void f_GainExp(int l_iExp);
    void f_AddWeaponExp(const std::string& l_strKey, int l_iGain);
    // ---- MP (the magic, docs/gameplay/33 §2): its top from the level and INT ("maxmp"), data/magic.json "hero"
    int f_MaxMp() const;
    int f_Mp() const;                       // sPlayer::m_iMp, -1 (a new game, an older save) reading as full
    void f_SetMp(int l_iMp);
    bool f_SpendMp(int l_iMp);              // false: not enough, nothing spent
    void f_GainMp(int l_iMp);               // a potion, a spring (Q181): up to the top, then "full" (-1)
    void f_FillMp() { m_oPl.m_iMp = -1; }   // full again
    float f_MagicPower() const { return f_AttrEffect(toms::stat_effect::g_pszMagicPower); }   // INT: % more spell damage
    void f_StepMp();                        // a step on a floor: every walkRegen.steps steps, walkRegen.mp back
    int f_MpSteps() const { return m_iMpSteps; }            // (an auto-play run's saved state, run_states.h)
    void f_SetMpSteps(int l_iN) { m_iMpSteps = l_iN; }

private:
    toms::cPlayerStats& m_oStats;
    sPlayer& m_oPl;
    toms::cEventBus& m_oBus;
    toms::cLocale& m_oLocale;
    toms::cOwnedGear& m_oGear;
    toms::sGameContent& m_oData;
    toms::sBattleTuning& m_oTuning;
    toms::cWeaponLevels& m_oWeaponLevels;
    sCombatState& m_oCs;
    toms::sMenuState& m_oMenuState;
    toms::sMetaSaveData& m_oMeta;
    toms::cRunStoryState& m_oRun;
    int m_iMpSteps = 0;   // steps since the last MP given back by walking
};

}  // namespace toms
