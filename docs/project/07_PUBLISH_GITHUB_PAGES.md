# 07 — Publish the web version to GitHub Pages

The web game is published as static files on the **`gh-pages` branch** of this repository.
GitHub Pages serves that branch at:

**https://wslhermesai.github.io/TOMS/**

(The URL is `https://<owner>.github.io/<repo>/`; for a fork it follows the fork's owner and name.)

## 1. One-time setup

On GitHub: **Settings → Pages → Build and deployment**:

- **Source:** *Deploy from a branch*
- **Branch:** `gh-pages`, folder **`/ (root)`**

This repository already has it (the old project deployed there). For a new fork or repository,
set it after the first publish has created the `gh-pages` branch.

You need **push access** to the repository, and git must be able to push from this machine (the
Git Credential Manager that comes with Git for Windows asks you to sign in once).

## 2. Publish (the normal way)

Double-click **`TOMS_Launcher.bat`** in the repository root and pick Web > "Publish the web game to GitHub Pages"
(or "Publish the web game: dry run"), or run **`tools\publish_web.cmd`** in a command prompt:

| Command | Does |
|---|---|
| `tools\publish_web.cmd` | builds the web release (`tools\release_web.cmd`), prepares the site, **asks**, then pushes |
| `tools\publish_web.cmd dryrun` | builds and prepares, shows what would change, pushes **nothing** |
| `tools\publish_web.cmd nobuild` | publishes the existing `Build\dist\TOMS-web` without rebuilding |

What happens:

1. `tools\release_web.cmd` builds the web release and packages it into `Build\dist\TOMS-web\` with
   **version-stamped file names**: `toms_game.<commit>-<time>.js/.wasm/.data` (the stamp is also
   in `version.txt`). Only `index.html` keeps its name.
2. `tools\publish_pages.ps1` checks out `gh-pages` into a temporary git worktree under `%TEMP%`,
   so your working copy and current branch are never touched.
3. In that worktree it deletes the old site, **except the previous version's stamped files**, then
   copies in the new package and a `.nojekyll` file (so GitHub serves the files as they are).
4. It lists the resulting site and the number of changed files, then asks:
   `Publish <stamp> to https://wslhermesai.github.io/TOMS/ now? (y/N)`.
5. On **y**: it commits `Deploy web build <stamp>` on `gh-pages` and pushes it. On anything else
   it stops and nothing is pushed. The temporary worktree is removed either way.
6. GitHub rebuilds the site in about **1–2 minutes** (GitHub → **Actions** shows the
   *pages build and deployment* run). Then open the URL.

Direct use of the script: `powershell -File tools\publish_pages.ps1 [-DryRun] [-Yes] [-Keep 1]`
(`-Yes` skips the question for automation; `-Keep` sets how many previous versions stay online).

## 3. Why version-stamped file names

**The downloaded files** ([engine 26](../engine/26_WEB_DOWNLOAD_ON_DEMAND.md)): the package also has `assets/` (every file
not in the core) and `web_files.json`. They keep their names; each is fetched as `assets/<path>?h=<md5>`, so a changed
file is a new URL and an unchanged one stays cached across releases. `tools/package.ps1` refuses to package when the
single- and multithreaded builds' `web_files.json` differ.

GitHub Pages sends files with a cache time of about 10 minutes, and browsers keep them too. With
fixed names (`toms_game.data`), a returning player could get the **new** page with a cached **old**
`.data` or `.wasm`, which fails with a black screen until a hard reload. With stamped names every
release is a new URL, so the files of one release always match.

`index.html` itself can still be cached for a few minutes. It then points at the *previous*
release's files, which is why the publish keeps the previous version's stamped files online: the
cached page keeps working until it refreshes. Older versions are removed on the next publish.

## 3b. The version number

The title screen shows the published version in its bottom left corner, as `v12`.

**`assets/data/version.json`:** `{ "number": 12, "sha": "abc1234" }`. `number` counts the publishes; `sha` is the short commit that was
published. `tools\bump_version.ps1` writes it. The game reads it by its key, `data.version`, and the package also copies it to the site, so
`https://wslhermesai.github.io/TOMS/version.json` shows what is live.

| `tools\publish_web.cmd` | The number |
|---|---|
| no file yet | created with 1 |
| a file | + 1, with the current commit's sha |
| `dryrun`, "no" at the question, nothing to publish, or a failure | put back as it was |
| `nobuild` | no + 1: the package already has its number inside. After the push, the file takes that number if it is higher |

- **Commit the file after publishing.** The script does not commit it, and the count lives in it. Another PC starts from the committed number.
- The `sha` is the last commit: changes not committed at publish time are in the build, but not in that commit.
- A broken file stops the publish rather than starting again from 1.
- No file: the title shows nothing there. The Windows package copies `assets/data` too, so it shows the last web number.
- Runs with `--fixed-dt` (the tests) hide it, so reference pictures do not change with each publish.
- The web build packs the data files only when it links, so `publish_web.cmd` removes the two `toms_game.html` files to force that.

## 4. Check it

- Open https://wslhermesai.github.io/TOMS/ (after 1–2 minutes). The title screen appears.
- F12 → Console: `bgfx ... ready: renderer=OpenGL ES 3.0` and `TOMS on bgfx`.
- A save survives a page reload (stored in the browser's IndexedDB, per player and per browser).
- Threads: GitHub Pages cannot send the COOP/COEP headers, so on the first visit `coi-serviceworker.js`
  installs itself and the page reloads once; after that the console shows `[jobs] 4 worker thread(s)` and
  `crossOriginIsolated` is `true`. `index.html?nothreads` loads the single-threaded build ([02](../engine/02_THREADS.md)).
- The automated test also works against the live site:
  `node tools\web_smoke_test.mjs https://wslhermesai.github.io/TOMS/ out\pages_smoke`

## 5. Manual publish (without the script)

```bat
tools\release_web.cmd
git fetch origin gh-pages
git worktree add --detach ..\TOMS-pages FETCH_HEAD
cd ..\TOMS-pages
:: delete the old files (keep the previous toms_game.<stamp>.* and toms_game_mt.<stamp>.* if you want cached pages to keep working)
git rm -r -q .
xcopy /e /y /q ..\TOMS\dist\TOMS-web\* .
type nul > .nojekyll
git add -A
git commit -m "Deploy web build"
git push origin HEAD:refs/heads/gh-pages
cd ..\TOMS
git worktree remove --force ..\TOMS-pages
```

## 6. Undo a bad release

The site is just the `gh-pages` branch, so an older release is one commit back:

```bat
git fetch origin gh-pages
git log --oneline FETCH_HEAD -5            :: find the good "Deploy web build ..." commit
git push --force origin <good-commit>:refs/heads/gh-pages
```

(`--force` rewrites the published branch; do it only to roll the site back.)

## 7. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| 404 at the URL | Pages not enabled for `gh-pages`, or the first deploy is still running | §1; wait for the Actions run |
| Push rejected / asks for a password | no push access, or git is not signed in | sign in through Git Credential Manager; check repository permissions |
| Old version still shows | page cached (up to ~10 min) | wait, or Ctrl+F5 |
| Black page | see [06 §7](05_BUILD_WEB.md#7-troubleshooting); check `canvas.width` in the console | |
| `No packaged web build in Build\dist\TOMS-web` | nothing built yet | run `tools\release_web.cmd` (or `tools\publish_web.cmd` without `nobuild`) |
| `Versioning: expected '...' exactly once` while packaging | a new Emscripten changed how the loader names its files | update the three replacements in `tools\package.ps1` |
