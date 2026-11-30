# 07 — 把 web 版發佈到 GitHub Pages

> 英文原文：[07_PUBLISH_GITHUB_PAGES.md](../07_PUBLISH_GITHUB_PAGES.md)

Web 版遊戲以靜態檔案的形式發佈在本 repository 的 **`gh-pages` 分支**上。
GitHub Pages 在以下網址提供這個分支：

**https://wslhermesai.github.io/TOMS/**

（網址是 `https://<owner>.github.io/<repo>/`；如果是 fork，就跟著 fork 的擁有者和名稱。）

## 1. 一次性設定

在 GitHub 上：**Settings → Pages → Build and deployment**：

- **Source：** *Deploy from a branch*
- **Branch：** `gh-pages`，資料夾 **`/ (root)`**

本 repository 已經設定好了（舊專案就部署在那裡）。如果是新的 fork 或 repository，
請在第一次發佈建立了 `gh-pages` 分支之後再設定。

你需要對 repository 有 **push 權限**，而且 git 必須能從這台機器 push（Git for Windows 附帶的
Git Credential Manager 會請你登入一次）。

## 2. 發佈（一般做法）

雙擊 repository 根目錄的 **`TOMS_Launcher.bat`**，選「網頁版」>「發佈網頁版到 GitHub Pages」
（或「發佈網頁版：試跑」），或在命令提示字元中執行 **`tools\publish_web.cmd`**：

| 指令 | 做什麼 |
|---|---|
| `tools\publish_web.cmd` | 建置 web release（`tools\release_web.cmd`）、準備網站、**詢問**，然後 push |
| `tools\publish_web.cmd dryrun` | 建置並準備，顯示會改變什麼，**不** push 任何東西 |
| `tools\publish_web.cmd nobuild` | 不重新建置，直接發佈現有的 `Build\dist\TOMS-web` |

會發生什麼：

1. `tools\release_web.cmd` 建置 web release，並以**加上版本戳記的檔名**打包到 `Build\dist\TOMS-web\`：
   `toms_game.<commit>-<time>.js/.wasm/.data`（戳記也寫在
   `version.txt`）。只有 `index.html` 保留原檔名。
2. `tools\publish_pages.ps1` 把 `gh-pages` checkout 到 `%TEMP%` 底下的暫時 git worktree，
   所以你的工作副本和目前分支完全不會被動到。
3. 在那個 worktree 中，它刪除舊網站，**但保留上一版加了戳記的檔案**，然後
   複製進新的套件和一個 `.nojekyll` 檔（讓 GitHub 原樣提供檔案）。
4. 它列出結果網站和變更檔案的數量，然後詢問：
   `Publish <stamp> to https://wslhermesai.github.io/TOMS/ now? (y/N)`。
5. 回答 **y**：它在 `gh-pages` 上提交 `Deploy web build <stamp>` 並 push。回答其他任何東西
   則停止，不會 push 任何東西。暫時的 worktree 無論如何都會被移除。
6. GitHub 大約 **1–2 分鐘**內重建網站（GitHub → **Actions** 會顯示
   *pages build and deployment* 的執行）。然後開啟網址。

直接使用腳本：`powershell -File tools\publish_pages.ps1 [-DryRun] [-Yes] [-Keep 1]`
（`-Yes` 為自動化略過詢問；`-Keep` 設定要在線上保留幾個舊版本）。

## 3. 為什麼要加版本戳記的檔名

**需要時才下載的檔案**（[engine 26](../../engine/zh_TW/26_WEB_DOWNLOAD_ON_DEMAND.md)）：發佈包裡還有 `assets/`（不在核心的每個
檔案）和 `web_files.json`。它們的檔名不變；每個都以 `assets/<路徑>?h=<md5>` 下載，所以改過的檔案就是新網址，沒改的在不同版本間
仍留在快取裡。單執行緒和多執行緒建置的 `web_files.json` 不同時，`tools/package.ps1` 會拒絕打包。

GitHub Pages 送出檔案時的快取時間大約 10 分鐘，瀏覽器也會保留它們。如果用
固定的檔名（`toms_game.data`），回訪的玩家可能拿到**新**的頁面，搭配快取中**舊**的
`.data` 或 `.wasm`，結果在強制重新載入之前都是黑畫面。用加了戳記的檔名，每個
版本都是新的網址，所以同一版本的檔案永遠互相匹配。

`index.html` 本身仍可能被快取幾分鐘。那時它指向的是*上一個*
版本的檔案，這就是發佈時要在線上保留上一版戳記檔案的原因：
快取的頁面在重新整理之前都能繼續運作。更舊的版本會在下一次發佈時移除。

## 3b. 版本號

標題畫面左下角顯示已發佈的版本，例如 `v12`。

**`assets/data/version.json`：** `{ "number": 12, "sha": "abc1234" }`。`number` 是發佈的次數；`sha` 是發佈時的短 commit。由
`tools\bump_version.ps1` 寫入。遊戲用 key `data.version` 讀取，打包時也會複製到網站，所以
`https://wslhermesai.github.io/TOMS/version.json` 可以看到線上的版本。

| `tools\publish_web.cmd` | 版本號 |
|---|---|
| 還沒有檔案 | 建立，值為 1 |
| 已有檔案 | + 1，並寫入目前 commit 的 sha |
| `dryrun`、詢問時回答「否」、沒有東西要發佈，或失敗 | 還原 |
| `nobuild` | 不 + 1：該封裝裡已有版本號。推送後，若它較大，檔案就採用它 |

- **發佈後請提交這個檔案。** 腳本不會提交，而次數就記在裡面。另一台電腦會從已提交的數字開始。
- `sha` 是最後一個 commit：發佈時未提交的變更會在建置中，但不在該 commit 中。
- 檔案損壞時會停止發佈，而不是從 1 重新開始。
- 沒有檔案時，標題該處不顯示。Windows 封裝也會複製 `assets/data`，所以會顯示最後的網頁版號碼。
- 使用 `--fixed-dt` 的執行（測試）會隱藏它，參考圖才不會每次發佈都改變。
- 網頁版只有在連結時才打包資料檔，所以 `publish_web.cmd` 會刪除兩個 `toms_game.html` 來強制連結。

## 4. 檢查

- 開啟 https://wslhermesai.github.io/TOMS/（1–2 分鐘後）。會出現標題畫面。
- F12 → Console：`bgfx ... ready: renderer=OpenGL ES 3.0` 和 `TOMS on bgfx`。
- 存檔在重新載入頁面後仍然存在（存在瀏覽器的 IndexedDB 中，每個玩家、每個瀏覽器各自一份）。
- 執行緒：GitHub Pages 無法送出 COOP/COEP 標頭，所以第一次造訪時 `coi-serviceworker.js`
  會自行安裝，頁面重新載入一次；之後主控台會顯示 `[jobs] 4 worker thread(s)`，且
  `crossOriginIsolated` 為 `true`。`index.html?nothreads` 會載入單執行緒版（[02](../../engine/zh_TW/02_THREADS.md)）。
- 自動測試也可以對線上網站執行：
  `node tools\web_smoke_test.mjs https://wslhermesai.github.io/TOMS/ out\pages_smoke`

## 5. 手動發佈（不用腳本）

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

（刪除舊檔案時，如果想讓快取的頁面繼續運作，請保留上一版的 `toms_game.<stamp>.*` 和 `toms_game_mt.<stamp>.*`。）

## 6. 撤回有問題的版本

網站就只是 `gh-pages` 分支，所以舊版本就在前一個 commit：

```bat
git fetch origin gh-pages
git log --oneline FETCH_HEAD -5            :: find the good "Deploy web build ..." commit
git push --force origin <good-commit>:refs/heads/gh-pages
```

（`--force` 會改寫已發佈的分支；只有在要把網站退回時才這樣做。）

## 7. 問題排除

| 症狀 | 原因 | 修正 |
|---|---|---|
| 網址出現 404 | 沒有為 `gh-pages` 開啟 Pages，或第一次部署還在執行 | §1；等 Actions 執行完 |
| Push 被拒 / 要求輸入密碼 | 沒有 push 權限，或 git 還沒登入 | 透過 Git Credential Manager 登入；檢查 repository 權限 |
| 仍然顯示舊版 | 頁面被快取（最多約 10 分鐘） | 等一下，或 Ctrl+F5 |
| 黑頁面 | 見 [06 §7](../05_BUILD_WEB.md#7-troubleshooting)；在主控台檢查 `canvas.width` | |
| `No packaged web build in Build\dist\TOMS-web` | 還沒建置任何東西 | 執行 `tools\release_web.cmd`（或不加 `nobuild` 的 `tools\publish_web.cmd`） |
| 打包時出現 `Versioning: expected '...' exactly once` | 新版 Emscripten 改了載入器命名檔案的方式 | 更新 `tools\package.ps1` 中的三處取代 |
