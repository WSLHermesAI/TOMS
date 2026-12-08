"""fetch_dq_monsters.py -- a monster dictionary for reference: every monster page of the Dragon Quest Wiki
(https://dragon-quest.org, CC BY-SA 3.0), its numbers in each game it appears in, written to reference/dq_monsters/.

For balancing only (docs/gameplay/32 §9): stats, resistances, drops, places. Pictures are NOT downloaded: a sprite is
kept as a link to its file page on the wiki (the owner, 2026-12-08).

    python tools/reference/fetch_dq_monsters.py            # everything (about 2,000 pages, ~45 requests, 1 s apart)
    python tools/reference/fetch_dq_monsters.py --limit 20 # a quick try
    python tools/reference/fetch_dq_monsters.py --page Tyrannodactyl

Output (reference/dq_monsters/):
    monsters/<slug>.json   one monster: its names, first game, source link, and per game its numbers ("versions": nes,
                           remake, ... when the page splits them)
    index.json             every monster: name, slug, games
    index.csv              one row per monster and game (version): the main numbers, for a quick look in a sheet
"""
import argparse
import csv
import hashlib
import json
import os
import re
import sys
import time
import urllib.parse
import urllib.request

API = "https://dragon-quest.org/w/api.php"
WIKI = "https://dragon-quest.org/w/index.php?title="
UA = {"User-Agent": "toms-reference-fetch/1.0 (monster stats for game balancing)"}
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "reference", "dq_monsters")
DELAY = 1.0   # seconds between requests: be gentle with the wiki


def f_Api(l_mapParams):
    l_mapParams = dict(l_mapParams, format="json", formatversion=2)
    l_strUrl = API + "?" + urllib.parse.urlencode(l_mapParams)
    for l_iTry in range(4):
        try:
            with urllib.request.urlopen(urllib.request.Request(l_strUrl, headers=UA), timeout=60) as l_oR:
                return json.load(l_oR)
        except Exception as l_oE:   # a hiccup: wait and try again
            print(f"  retry {l_iTry + 1}: {l_oE}", file=sys.stderr)
            time.sleep(5 * (l_iTry + 1))
    raise RuntimeError("the wiki does not answer: " + l_strUrl)


def f_ListMonsterPages():
    l_vTitles, l_mapCont = [], {}
    while True:
        l_jD = f_Api({"action": "query", "list": "embeddedin", "eititle": "Template:Monster Infobox", "eilimit": 500, "einamespace": 0, **l_mapCont})
        l_vTitles += [l_jP["title"] for l_jP in l_jD["query"]["embeddedin"]]
        if "continue" not in l_jD:
            return sorted(set(l_vTitles))
        l_mapCont = l_jD["continue"]
        time.sleep(DELAY)


def f_FetchCategories(l_vTitles):
    """Each page's categories: "<game> enemies" -> the games it appears in (also for a page with no stats table); the
    others (Dinosaurs, Slimes, Bosses, ...) -> its kind. Returns (games, kinds)."""
    l_mapOut, l_mapKinds, l_mapCont = {}, {}, {}
    while True:
        l_jD = f_Api({"action": "query", "prop": "categories", "cllimit": "max", "clshow": "!hidden", "titles": "|".join(l_vTitles), **l_mapCont})
        for l_jP in l_jD["query"].get("pages", []):
            for l_jC in l_jP.get("categories", []):
                l_m = re.match(r"Category:(.*) enemies$", l_jC["title"])
                if l_m:
                    l_mapOut.setdefault(l_jP["title"], set()).add(l_m.group(1))
                elif not re.search(r"(stubs?|pages?|articles?|needing|images?|templates?)$|^Category:(Articles|Pages) ", l_jC["title"], flags=re.I):
                    l_mapKinds.setdefault(l_jP["title"], set()).add(l_jC["title"].split(":", 1)[1])
        if "continue" not in l_jD:
            return l_mapOut, l_mapKinds
        l_mapCont = l_jD["continue"]
        time.sleep(DELAY)


def f_FetchWikitext(l_vTitles):
    l_jD = f_Api({"action": "query", "prop": "revisions", "rvprop": "content", "rvslots": "main", "titles": "|".join(l_vTitles)})
    l_mapOut = {}
    for l_jP in l_jD["query"].get("pages", []):
        l_vRev = l_jP.get("revisions") or []
        if l_vRev:
            l_mapOut[l_jP["title"]] = l_vRev[0]["slots"]["main"]["content"]
    return l_mapOut


# ---- a small wikitext reader: templates with nested {{ }} and [[ ]] ----

def f_Templates(l_strText):
    """Every top-level {{...}} as (start, end, inner text)."""
    l_vOut, l_iDepth, l_iStart, l_iI = [], 0, -1, 0
    while l_iI < len(l_strText) - 1:
        l_str2 = l_strText[l_iI:l_iI + 2]
        if l_str2 == "{{":
            if l_iDepth == 0:
                l_iStart = l_iI
            l_iDepth += 1
            l_iI += 2
        elif l_str2 == "}}" and l_iDepth > 0:
            l_iDepth -= 1
            l_iI += 2
            if l_iDepth == 0:
                l_vOut.append((l_iStart, l_iI, l_strText[l_iStart + 2:l_iI - 2]))
        else:
            l_iI += 1
    return l_vOut


def f_SplitParams(l_strInner):
    """A template's inner text split at its own | (not those inside {{ }} or [[ ]])."""
    l_vParts, l_strCur, l_iCurly, l_iSquare, l_iI = [], "", 0, 0, 0
    while l_iI < len(l_strInner):
        l_str2 = l_strInner[l_iI:l_iI + 2]
        if l_str2 == "{{": l_iCurly += 1; l_strCur += l_str2; l_iI += 2; continue
        if l_str2 == "}}": l_iCurly -= 1; l_strCur += l_str2; l_iI += 2; continue
        if l_str2 == "[[": l_iSquare += 1; l_strCur += l_str2; l_iI += 2; continue
        if l_str2 == "]]": l_iSquare -= 1; l_strCur += l_str2; l_iI += 2; continue
        l_ch = l_strInner[l_iI]
        if l_ch == "|" and l_iCurly == 0 and l_iSquare == 0:
            l_vParts.append(l_strCur); l_strCur = ""
        else:
            l_strCur += l_ch
        l_iI += 1
    l_vParts.append(l_strCur)
    l_strName = l_vParts[0].strip()
    l_mapP = {}
    for l_strP in l_vParts[1:]:
        if "=" in l_strP:
            l_strK, l_strV = l_strP.split("=", 1)
            l_mapP[l_strK.strip()] = l_strV.strip()
    return l_strName, l_mapP


IMAGES = "https://dragon-quest.org/w/images/"


def f_ImageUrl(l_strFile):
    """A wiki file name -> the image itself (MediaWiki keeps it at images/<md5[0]>/<md5[0:2]>/<name>). No download."""
    l_strName = l_strFile.strip().replace(" ", "_")
    l_strName = l_strName[:1].upper() + l_strName[1:]
    l_strHash = hashlib.md5(l_strName.encode("utf-8")).hexdigest()
    return IMAGES + l_strHash[0] + "/" + l_strHash[:2] + "/" + urllib.parse.quote(l_strName)


def f_FileLinks(l_strValue):
    """[[File:X.png|...]] / [[Image:X.png]] -> direct links to the images on the wiki (no download)."""
    return [f_ImageUrl(l_strF) for l_strF in re.findall(r"\[\[(?:File|Image):([^|\]]+)", l_strValue, flags=re.I)]


def f_Clean(l_strV):
    """Wikitext -> plain text: links, fractions, small templates, line breaks."""
    l_strV = re.sub(r"\[\[(?:File|Image):[^\]]*\]\]", "", l_strV, flags=re.I)
    l_strV = re.sub(r"<!--.*?-->", "", l_strV, flags=re.S)
    for _ in range(4):   # inner templates first
        l_strV = re.sub(r"\{\{\s*fraction\s*\|\s*([^|}]*)\|\s*([^|}]*)\}\}", r" \1/\2", l_strV, flags=re.I)
        l_strV = re.sub(r"\{\{\s*(?:tt|nihongo)\s*\|\s*([^|}]*)(?:\|[^}]*)?\}\}", r"\1", l_strV, flags=re.I)
        l_strV = re.sub(r"\{\{\s*([^|{}]*)\|([^{}]*)\}\}", lambda l_m: l_m.group(2).split("|")[0], l_strV)
        l_strV = re.sub(r"\{\{\s*([^|{}]*)\}\}", r"\1", l_strV)
    l_strV = re.sub(r"\[\[[^\]|]*\|([^\]]*)\]\]", r"\1", l_strV)
    l_strV = re.sub(r"\[\[([^\]]*)\]\]", r"\1", l_strV)
    l_strV = re.sub(r"<br\s*/?>", "; ", l_strV, flags=re.I)
    l_strV = re.sub(r"<[^>]+>", "", l_strV)
    l_strV = l_strV.replace("'''", "").replace("''", "")
    l_strV = re.sub(r"\s+", " ", l_strV).strip(" ;")
    return l_strV


def f_Value(l_strV):
    """A plain number stays a number ("3,848" -> 3848)."""
    l_strS = l_strV.replace(",", "").strip()
    if re.fullmatch(r"-?\d+", l_strS):
        return int(l_strS)
    if re.fullmatch(r"-?\d+\.\d+", l_strS):
        return float(l_strS)
    return l_strV


SPRITE_KEYS = re.compile(r"(^|-)(sprite|sprites|image|images|img)$", re.I)


def f_Entry(l_mapP):
    """A game template's parameters -> {"versions": {prefix: {...}}} or a flat dict; sprites as links."""
    l_setPrefixes = {l_strK.split("-", 1)[0] for l_strK in l_mapP if "-" in l_strK and l_strK.split("-", 1)[0] + "-hp" in l_mapP}
    l_mapMain, l_mapVers = {}, {}
    for l_strK, l_strV in l_mapP.items():
        l_strPre, l_strKey = (l_strK.split("-", 1) if "-" in l_strK and l_strK.split("-", 1)[0] in l_setPrefixes else ("", l_strK))
        l_mapTo = l_mapVers.setdefault(l_strPre, {}) if l_strPre else l_mapMain
        if SPRITE_KEYS.search(l_strKey) or SPRITE_KEYS.search(l_strK):
            l_vLinks = f_FileLinks(l_strV)
            if l_vLinks:
                l_mapTo.setdefault("sprites", []).extend(l_vLinks)
            continue
        l_strClean = f_Clean(l_strV)
        if l_strClean != "":
            l_mapTo[l_strKey] = f_Value(l_strClean)
    if l_mapVers:
        l_mapMain["versions"] = l_mapVers
    return l_mapMain


GENERIC_HEADS = {"", "details", "appearances", "characteristics", "abilities", "stats", "statistics", "battle", "in battle",
                 "boss battle", "boss encounter", "other appearances", "monster stats"}
HEADING = re.compile(r"^(={2,4})\s*(.*?)\s*\1\s*$", re.M)


def f_ParsePage(l_strTitle, l_strText, l_mapGameNames):
    l_jM = {"name": l_strTitle, "source": WIKI + urllib.parse.quote(l_strTitle.replace(" ", "_")),
            "license": "CC BY-SA 3.0, Dragon Quest Wiki (dragon-quest.org)", "games": []}
    l_vHeads = [(l_m.start(), len(l_m.group(1)), l_m.group(2).strip()) for l_m in HEADING.finditer(l_strText)]
    for l_iS, l_iE, l_strInner in f_Templates(l_strText):
        l_strName, l_mapP = f_SplitParams(l_strInner)
        if l_strName.lower() == "monster infobox":
            for l_strK in ("kanji", "romanji", "old", "firstappear", "caption"):
                if l_strK in l_mapP and f_Clean(l_mapP[l_strK]):
                    l_jM["first_game" if l_strK == "firstappear" else l_strK] = f_Clean(l_mapP[l_strK])
            if f_FileLinks(l_mapP.get("image", "")):
                l_jM["art"] = f_FileLinks(l_mapP["image"])
            continue
        if not re.search(r"(Enemy|Monster|Boss)$", l_strName, flags=re.I) or not l_mapP:
            continue
        # the outline of headings above it: the game is the deepest one written as a game template ({{DQ2}}); the
        # headings under it ("Vicious", "First form", ...) are its variant
        l_vStack = []
        for l_iH, l_iLv, l_strH in l_vHeads:
            if l_iH >= l_iS:
                break
            l_vStack = [l_t for l_t in l_vStack if l_t[0] < l_iLv] + [(l_iLv, l_strH)]
        l_iGame = max([l_iK for l_iK, (_, l_strH) in enumerate(l_vStack) if "{{" in l_strH], default=-1)
        l_strGame = l_mapGameNames.get(l_vStack[l_iGame][1], f_Clean(l_vStack[l_iGame][1])) if l_iGame >= 0 else ""
        l_vVariant = [f_Clean(l_strH) for _, l_strH in l_vStack[l_iGame + 1:] if f_Clean(l_strH).lower() not in GENERIC_HEADS]
        l_jE = {"game": l_strGame, "template": l_strName}
        if l_vVariant:
            l_jE["variant"] = " / ".join(l_vVariant)
        l_jE.update(f_Entry(l_mapP))
        l_jM["games"].append(l_jE)
    return l_jM


def f_GameNames(l_vHeadings):
    """Each heading's {{DQ2}}-style template -> the game's title (the wiki expands it once, cached)."""
    l_mapOut, l_vTodo = {}, [l_strH for l_strH in sorted(set(l_vHeadings)) if "{{" in l_strH]
    for l_iI in range(0, len(l_vTodo), 40):
        l_vChunk = l_vTodo[l_iI:l_iI + 40]
        l_strText = "\n@@@\n".join(l_vChunk)
        l_jD = f_Api({"action": "expandtemplates", "text": l_strText, "prop": "wikitext"})
        l_vParts = l_jD["expandtemplates"]["wikitext"].split("\n@@@\n")
        for l_strH, l_strX in zip(l_vChunk, l_vParts):
            l_strLink = re.search(r"\[\[([^\]|]+)", l_strX)
            l_mapOut[l_strH] = (l_strLink.group(1) if l_strLink else f_Clean(l_strX)).strip()
        time.sleep(DELAY)
    return l_mapOut


def f_Slug(l_strName):
    return re.sub(r"[^a-z0-9]+", "_", l_strName.lower()).strip("_") or "monster"


def main():
    l_oAp = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    l_oAp.add_argument("--limit", type=int, default=0, help="only the first N pages (a try)")
    l_oAp.add_argument("--page", action="append", help="only this page (repeatable)")
    l_oArgs = l_oAp.parse_args()

    l_vTitles = l_oArgs.page or f_ListMonsterPages()
    if l_oArgs.limit:
        l_vTitles = l_vTitles[:l_oArgs.limit]
    print(f"{len(l_vTitles)} monster pages")
    l_mapTexts = {}
    for l_iI in range(0, len(l_vTitles), 50):
        l_mapTexts.update(f_FetchWikitext(l_vTitles[l_iI:l_iI + 50]))
        print(f"  read {min(l_iI + 50, len(l_vTitles))} / {len(l_vTitles)}")
        time.sleep(DELAY)
    l_vHeads = [l_m.group(2).strip() for l_strT in l_mapTexts.values() for l_m in HEADING.finditer(l_strT)]
    l_mapGames = f_GameNames(l_vHeads)

    l_mapCats, l_mapKinds = {}, {}
    for l_iI in range(0, len(l_vTitles), 50):
        l_mapG, l_mapK = f_FetchCategories(l_vTitles[l_iI:l_iI + 50])
        l_mapCats.update(l_mapG)
        l_mapKinds.update(l_mapK)
        time.sleep(DELAY)
    l_mapPages = {l_strT: f_ParsePage(l_strT, l_mapTexts[l_strT], l_mapGames) for l_strT in l_mapTexts}
    # a stats table under no game heading: its game from the same template elsewhere (DQ2Enemy -> Dragon Quest II ...)
    l_mapByTemplate = {}
    for l_jM in l_mapPages.values():
        for l_jE in l_jM["games"]:
            if l_jE["game"]:
                l_mapByTemplate.setdefault(l_jE["template"], {}).setdefault(l_jE["game"], 0)
                l_mapByTemplate[l_jE["template"]][l_jE["game"]] += 1
    for l_strT, l_jM in l_mapPages.items():
        for l_jE in l_jM["games"]:
            if not l_jE["game"] and l_jE["template"] in l_mapByTemplate:
                l_jE["game"] = max(l_mapByTemplate[l_jE["template"]].items(), key=lambda l_kv: l_kv[1])[0]
        l_jM["appears_in"] = sorted(l_mapCats.get(l_strT, set()))
        l_jM["categories"] = sorted(l_mapKinds.get(l_strT, set()))

    os.makedirs(os.path.join(OUT, "monsters"), exist_ok=True)
    l_vIndex, l_vRows, l_setSlugs = [], [], set()
    for l_strTitle in sorted(l_mapTexts):
        l_jM = l_mapPages[l_strTitle]
        l_strSlug = f_Slug(l_strTitle)
        while l_strSlug in l_setSlugs:
            l_strSlug += "_"
        l_setSlugs.add(l_strSlug)
        with open(os.path.join(OUT, "monsters", l_strSlug + ".json"), "w", encoding="utf-8", newline="\n") as l_oF:
            json.dump(l_jM, l_oF, ensure_ascii=False, indent=1)
            l_oF.write("\n")
        l_vIndex.append({"name": l_strTitle, "file": "monsters/" + l_strSlug + ".json", "first_game": l_jM.get("first_game", ""),
                         "games": sorted({l_jE["game"] for l_jE in l_jM["games"]} | set(l_jM["appears_in"]))})
        for l_jE in l_jM["games"]:
            for l_strVer, l_jV in (l_jE.get("versions") or {"": l_jE}).items():
                l_jRow = dict(l_jE, **l_jV) if l_strVer else l_jE
                l_vRows.append({"name": l_strTitle, "game": l_jE["game"], "variant": l_jE.get("variant", ""), "version": l_strVer,
                                **{l_strK: l_jRow.get(l_strK, "") for l_strK in ("hp", "mp", "attack", "defense", "agility", "evasion", "exp", "gold", "family", "locations")},
                                "file": "monsters/" + l_strSlug + ".json"})
    with open(os.path.join(OUT, "index.json"), "w", encoding="utf-8", newline="\n") as l_oF:
        json.dump({"source": "https://dragon-quest.org (Dragon Quest Wiki)", "license": "CC BY-SA 3.0",
                   "fetched": time.strftime("%Y-%m-%d"), "monsters": l_vIndex}, l_oF, ensure_ascii=False, indent=1)
        l_oF.write("\n")
    with open(os.path.join(OUT, "index.csv"), "w", encoding="utf-8-sig", newline="") as l_oF:
        l_oW = csv.DictWriter(l_oF, fieldnames=list(l_vRows[0].keys()) if l_vRows else ["name"])
        l_oW.writeheader()
        l_oW.writerows(l_vRows)
    print(f"wrote {len(l_vIndex)} monsters, {len(l_vRows)} game rows -> {OUT}")
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import make_dq_monster_html   # the page (dq_monsters.html) from the files just written
    make_dq_monster_html.main()


if __name__ == "__main__":
    main()
