// skill_picker_test.cpp -- skill_picker.h: the moves the battle's skill picker lists for a weapon (Q37). Plain data, no
// game. Exits 0 on success.
#include "skill_picker.h"

#include "special_moves.h"

#include <json.hpp>

#include <cstdio>
#include <string>

static int g_iFail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FAIL: %s\n", std::string(msg).c_str()); g_iFail++; } } while (0)

int main() {
    const toms::sSpecialMoveTable l_oT = toms::f_SpecialMovesFromJson(nlohmann::json::parse(R"({
        "_comment": "not a move",
        "cyclone": { "name": "skill.cyclone", "weapon": "bow", "use": "ultimate", "play": { "kind": "mash", "points": 3 } },
        "falcon":  { "name": "skill.falcon", "weapon": "bow", "use": "ultimate", "play": { "kind": "mash", "points": 3 } },
        "arrows":  { "name": "skill.arrows", "weapon": "bow", "use": "skill", "play": { "kind": "mash", "points": 3 } },
        "guard_x": { "name": "skill.guard_x", "weapon": "bow", "use": "guard", "play": { "kind": "mash", "points": 3 } },
        "tiger":   { "name": "skill.tiger", "weapon": "sword", "use": "ultimate", "play": { "kind": "mash", "points": 3 } },
        "free":    { "name": "skill.free", "use": "ultimate", "play": { "kind": "mash", "points": 3 } }
    })"));
    auto f_Ids = [](const std::vector<const toms::sSpecialMove*>& l_vM) {
        std::string l_str;
        for (const toms::sSpecialMove* l_p : l_vM) l_str += (l_str.empty() ? "" : ",") + l_p->m_strId;
        return l_str;
    };
    CHECK(f_Ids(toms::f_SkillPickMoves(l_oT, "bow", "falcon")) == "falcon,arrows,cyclone",
          "the bound move first, then the weapon's other ultimates and skills by id, no guard move: " + f_Ids(toms::f_SkillPickMoves(l_oT, "bow", "falcon")));
    CHECK(f_Ids(toms::f_SkillPickMoves(l_oT, "bow", "")) == "arrows,cyclone,falcon", "nothing bound: the weapon's moves by id");
    CHECK(f_Ids(toms::f_SkillPickMoves(l_oT, "sword", "free")) == "free,tiger", "a scenario may bind a move of no weapon: it comes first");
    CHECK(f_Ids(toms::f_SkillPickMoves(l_oT, "sword", "missing")) == "tiger", "a bound id not in the table is left out");
    CHECK(toms::f_SkillPickMoves(l_oT, "staff", "").empty(), "a weapon with no move: an empty list");
    CHECK(f_Ids(toms::f_SkillPickMoves(l_oT, "", "tiger")) == "tiger", "no weapon: only the bound move");
    if (g_iFail) { std::printf("skill_picker_test: %d failed\n", g_iFail); return 1; }
    std::printf("skill_picker_test: OK\n");
    return 0;
}
