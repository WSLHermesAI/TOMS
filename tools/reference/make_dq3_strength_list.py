"""make_dq3_strength_list.py -- DQReference/dq3_by_strength.md and .csv: every Dragon Quest III monster (the original,
"The Seeds of Salvation", and the HD-2D Remake) sorted by how strong it is, with a strength level 1-70 that is the
floor of our tower where a monster that strong would stand (the owner, 2026-12-18: the curve follows DQ3, Q64).

    python tools/reference/make_dq3_strength_list.py

Strength = HP^0.5 * ATK^0.3 * DEF^0.1 * AGI^0.1 (the owner, 2026-12-18: HP first, the other stats add to it). The
weights are the mix that best matches DQ3's own EXP order (Spearman 0.963 Remake, 0.933 original; HP alone 0.951 /
0.909); MP made the match worse, so it has no weight. Lv = its place among the game's regular
monsters (bosses, metal and post-game monsters left out of the count), spread over 1-70, so the tower climbs the way
DQ3 does. The others get the Lv of a regular monster as strong. A monster with no ATK (it only casts or explodes) gets
the Lv of the regular monster nearest its EXP. Reference only: nothing here goes into the game.
"""
import csv
import json
import math
import os

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DIR = os.path.join(ROOT, "DQReference")
GAMES = [("Dragon Quest III HD-2D Remake", "remake"), ("Dragon Quest III: The Seeds of Salvation", "original")]
FLOORS = 70
# the same weights as the tower's curve (tools/balance/model.json mapping.strength, docs/gameplay/34 §2.2)
with open(os.path.join(ROOT, "tools", "balance", "model.json"), encoding="utf-8") as g_oModel:
    WEIGHTS = tuple(json.load(g_oModel)["mapping"]["strength"].items())
# DQ3's post-game: monsters met only here are past the story's end (our mode after the tower, Q31)
POST_GAME = ("Temple of Trials", "Cloudsgate Citadel", "Citadel Tower")


def f_Num(l_v):
    try:
        return float(str(l_v).replace(",", ""))
    except ValueError:
        return None


def f_Strength(l_m):
    return math.exp(sum(l_fW * math.log(max(1.0, l_m[l_strK] or 1.0)) for l_strK, l_fW in WEIGHTS))


def f_IsPostGame(l_strWhere):
    l_vParts = [p.strip() for p in l_strWhere.split(";") if p.strip()]
    return bool(l_vParts) and all(any(p.startswith(g) for g in POST_GAME) for p in l_vParts)


def f_Load(l_strGame):
    l_vOut = []
    with open(os.path.join(DIR, "index.csv"), encoding="utf-8-sig") as l_oF:
        for l_r in csv.DictReader(l_oF):
            if l_r["game"] != l_strGame:
                continue
            l_fHp, l_fAtk, l_fDef = f_Num(l_r["hp"]), f_Num(l_r["attack"]), f_Num(l_r["defense"])
            if l_fHp is None or l_fAtk is None or l_fDef is None:
                continue
            with open(os.path.join(DIR, l_r["file"]), encoding="utf-8") as l_oM:
                l_jM = json.load(l_oM)
            l_bBoss = any(c.startswith("Dragon Quest III") and c.endswith("bosses") for c in l_jM.get("categories", []))
            # metal monsters: tiny HP behind a wall of DEF, worth far more EXP than their stats say
            l_bMetal = (l_fDef >= 255 and l_fHp <= 20) or "metal" in l_r["name"].lower()
            l_vOut.append({
                "name": l_r["name"], "variant": l_r["variant"], "hp": l_fHp, "mp": f_Num(l_r["mp"]), "atk": l_fAtk,
                "def": l_fDef, "agi": f_Num(l_r["agility"]), "exp": f_Num(l_r["exp"]) or 0, "gold": f_Num(l_r["gold"]),
                "family": l_r["family"] if l_r["family"] not in ("", "None") else "",
                "where": l_r["locations"], "boss": l_bBoss, "metal": l_bMetal, "post": f_IsPostGame(l_r["locations"]),
                "noatk": l_fAtk <= 0,
            })
            l_vOut[-1]["strength"] = f_Strength(l_vOut[-1])
    l_vReg = sorted((m for m in l_vOut if not (m["boss"] or m["metal"] or m["post"] or m["noatk"])),
                    key=lambda m: m["strength"])
    for l_i, l_m in enumerate(l_vReg):
        l_m["lv"] = 1 + round(l_i / max(1, len(l_vReg) - 1) * (FLOORS - 1))
    for l_m in l_vOut:
        if "lv" in l_m:
            continue
        if l_m["noatk"]:
            # no attack to measure: as strong as the regular monster worth the nearest EXP
            l_oNear = min(l_vReg, key=lambda r: abs(math.log(r["exp"] + 1) - math.log(l_m["exp"] + 1)))
            l_m["lv"], l_m["strength"] = l_oNear["lv"], l_oNear["strength"]
        else:
            l_vBelow = [r for r in l_vReg if r["strength"] <= l_m["strength"]]
            l_m["lv"] = l_vBelow[-1]["lv"] if l_vBelow else 1
    l_vOut.sort(key=lambda m: (m["lv"], m["strength"]))
    return l_vOut


def f_Fmt(l_f):
    return "" if l_f is None else str(int(l_f))


def f_Kind(l_m):
    return " ".join(l_strK for l_strK, l_strKey in (("boss", "boss"), ("metal", "metal"), ("post-game", "post"),
                                                     ("no ATK", "noatk")) if l_m[l_strKey])


def main():
    l_vCsv = []
    l_vMd = ["# Dragon Quest III monsters by strength (reference only)", "",
             "Made by `tools/reference/make_dq3_strength_list.py` from `index.csv` (Dragon Quest Wiki, CC BY-SA 3.0).",
             "Nothing here goes into the game: it is the shape of the curve our tower follows (Q64).", "",
             "- **Strength** = HP^0.5 × ATK^0.3 × DEF^0.1 × AGI^0.1: HP counts most, the other stats add to it. These weights",
             "  best match DQ3's own EXP order (Spearman 0.963 Remake, 0.933 original; HP alone 0.951 / 0.909). MP has",
             "  no weight: it made the match worse.",
             "- **Lv 1–70**: the floor of our tower where a monster that strong stands, by its place among DQ3's regular",
             "  monsters. Bosses, metals and post-game monsters are not counted; they get the Lv of the strongest regular",
             "  monster at or under them (so the post-game's are mostly Lv 70: our mode after the tower, Q31).",
             "- **no ATK**: it only casts or explodes; its Lv is that of the regular monster nearest its EXP.",
             "- Spell casters are stronger than their ATK says; metals are worth far more EXP than their stats.", ""]
    for l_strGame, l_strTag in GAMES:
        l_vM = f_Load(l_strGame)
        l_vMd += ["## " + l_strGame + " (%d monsters)" % len(l_vM), "",
                  "| # | Lv | Monster | Kind | Strength | HP | MP | ATK | DEF | AGI | EXP | Gold | Family | Where |",
                  "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|"]
        for l_i, l_m in enumerate(l_vM, 1):
            l_strName = l_m["name"] + (" (" + l_m["variant"] + ")" if l_m["variant"] else "")
            l_vMd.append("| %d | %d | %s | %s | %d | %s | %s | %s | %s | %s | %s | %s | %s | %s |" % (
                l_i, l_m["lv"], l_strName, f_Kind(l_m), round(l_m["strength"]), f_Fmt(l_m["hp"]), f_Fmt(l_m["mp"]),
                f_Fmt(l_m["atk"]), f_Fmt(l_m["def"]), f_Fmt(l_m["agi"]), f_Fmt(l_m["exp"]), f_Fmt(l_m["gold"]),
                l_m["family"], l_m["where"].replace("|", "/")))
            l_vCsv.append([l_strTag, l_i, l_m["lv"], l_strName, f_Kind(l_m), round(l_m["strength"], 1)] +
                          [f_Fmt(l_m[k]) for k in ("hp", "mp", "atk", "def", "agi", "exp", "gold")] +
                          [l_m["family"], l_m["where"]])
        l_vMd.append("")
    with open(os.path.join(DIR, "dq3_by_strength.md"), "w", encoding="utf-8", newline="\n") as l_oF:
        l_oF.write("\n".join(l_vMd))
    with open(os.path.join(DIR, "dq3_by_strength.csv"), "w", encoding="utf-8-sig", newline="") as l_oF:
        l_oW = csv.writer(l_oF)
        l_oW.writerow(["version", "rank", "lv", "name", "kind", "strength", "hp", "mp", "atk", "def", "agi", "exp",
                       "gold", "family", "where"])
        l_oW.writerows(l_vCsv)
    print("wrote DQReference/dq3_by_strength.md and .csv (%d rows)" % len(l_vCsv))


if __name__ == "__main__":
    main()
