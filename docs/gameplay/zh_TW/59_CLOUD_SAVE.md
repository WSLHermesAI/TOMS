> 英文原文：[59_CLOUD_SAVE.md](../59_CLOUD_SAVE.md)

# 59. 雲端存檔（2027-01-02）

**狀態：Windows 版已完成。在 `assets/data/cloud.json` 填入遊戲的 Google ID（§4）之前，玩家看不到這個功能。** 已用同一台電腦上的假 Google 試過（§6），還沒有用真正的 Google 試過。網頁版和 Android 版還沒有做。

您的要求：能登入，讓存檔在任何裝置使用，而且存檔放在玩家自己的雲端。

## 1. 已決定的事（您的回答，2027-01-02）

| 問題 | 回答 |
|---|---|
| Q327 存檔放在哪裡？ | 一定存在裝置上，並複製到玩家自己的 Google 雲端硬碟 |
| Q328 Facebook？ | 不做：它不能替玩家存檔案 |
| Q329 向 Google 登記遊戲？ | 要（§4） |
| Q330 兩邊都改過？ | 顯示兩邊的遊玩時間，由玩家決定 |

Google 雲端硬碟讓每個程式在玩家自己的硬碟裡有一個隱藏資料夾，不需要我們的伺服器，也沒有費用。遊戲只要求這個資料夾的權限（`drive.appdata`），看不到玩家的其他檔案。

## 2. 玩家看到什麼

1. 設定 > **雲端存檔**：瀏覽器開啟，玩家同意後回到遊戲。再按一次是登出。
2. **存檔有變動時，從第一次變動起 5 分鐘後上傳**，傳的是當時最新的內容。9:03 變動、9:04 又變動：只在 9:08 傳一次。之後再有變動，才開始下一個 5 分鐘。
3. **手動存檔會立刻上傳。** 結束遊戲時，還在等待的變動也會上傳：視窗先關閉，遊戲最多再花 4 秒。來不及傳的，下次啟動時再傳。
4. 換一台裝置登入後，就看到存檔。
5. **兩邊都玩過？** 對話框並列兩份：遊玩時間、樓層、等級、日期，玩得比較久的會標示出來，由玩家選擇。在標題畫面按 Esc 是以後再決定；在遊戲中按 Esc 是用這台的。
6. 沒有網路時，設定和存檔頁會說明，5 分鐘後再試。遊戲不會停下來等。

只有雲端那份變動過：直接採用，不詢問；但玩家正在玩那一格時會先詢問。
**選擇不會讓存檔消失：** 被取代或沒被選的那一份，留在 `save/replaced/slot<n>/`（每格保留最近一份）。

## 3. 怎麼運作

- **每格存檔打包成一個檔案**（`slot1.json`），和它的指紋（內容的 MD5）、存檔版本用同一個請求傳送，所以兩者不會對不上。只傳有變動的格子。
- **往哪邊傳**（`f_CloudStep`）：遊戲記得兩邊上次相同時的指紋。這台的不同：上傳。雲端的不同：下載。兩邊都不同：詢問。
- 在這台刪掉的存檔不會自己回來。雲端若是較新版遊戲的存檔，不去動它。損壞的檔案不會取代任何東西。
- 網路在自己的執行緒上工作；存檔格由遊戲的執行緒讀寫，照舊經過 `cSaveStore`。
- 登入採用 Google 給桌面程式的做法：PKCE，並回覆到 `127.0.0.1`，回覆必須帶有這次登入自己的 state。遊戲看不到密碼。帳號的金鑰只有這個 Windows 使用者能解開（DPAPI），放在 `save/cloud.json`，複製到別台電腦沒有用。

| 部分 | 位置 |
|---|---|
| 規則：5 分鐘、ID、Google 的網址 | `assets/data/cloud.json` |
| 整體和它的執行緒 | `cCloudSave`（`src/core/game/cloud/cloud_save.h`） |
| 5 分鐘的計時 | `cCloudClock`（`cloud_clock.h`） |
| Google 登入和雲端硬碟 | `cGoogleDrive`（`google_drive.h`） |
| 網路、瀏覽器、加密 | `cCloudPlatform`（`cloud_platform_win.cpp`）：其他平台各寫自己的 |
| 遊戲端：存檔格、詢問 | `core/game_cloud.cpp` |

## 4. 只有您能做的事

在 [Google Cloud 主控台](https://console.cloud.google.com/)：

1. 建立專案，開啟 **Google Drive API**。
2. 填寫同意畫面：類型選「外部」，填遊戲名稱、聯絡信箱；加入權限 `.../auth/drive.appdata`。
3. **發布應用程式。** 狀態是「測試中」時，只有列入名單的測試者能登入，而且 7 天後會被 Google 登出。
4. 建立類型為 **電腦版應用程式** 的用戶端 ID。
5. 在 `assets/data/cloud.json`，把 ID 填入 `"googleClientId"`，把「用戶端密鑰」填入 `"googleClientSecret"`。每一份遊戲都帶著它，所以 Google 不把桌面程式的這個密鑰當成機密。**絕對不要填帳號的密碼。**

其他平台以後各需要自己的用戶端 ID。

## 5. 以後

| 平台 | 登入 | 備註 |
|---|---|---|
| 網頁 | Google 的網頁登入 | 網址要先向 Google 登記 |
| Android | Google 內建登入 | |
| iPhone | 瀏覽器 | Apple 可能要求加上「使用 Apple 登入」，到時再確認 |

## 6. 測試

- `unit.cloud_save_test`：記憶體裡的假 Google：5 分鐘、手動存檔、登入和偽造的回覆、第二台裝置、兩邊都改過、沒有網路、雲端硬碟滿了、損壞和較新的檔案、失效的金鑰。
- `unit.cloud_platform_test`：Windows 真正的網路、回覆頁面和加密，不離開這台電腦。
- `unit.sha256_test`。
- 手動：`toms_game.exe --cloud=<rules.json>` 用另一份規則（例如別的網址、較短的等待）啟動雲端存檔，腳本執行時也可以。沒有這個選項時，測試和腳本執行都不會碰到雲端。

## 資料來源

- https://developers.google.com/workspace/drive/api/guides/appdata
- https://developers.google.com/workspace/drive/api/guides/api-specific-auth
- https://developers.google.com/accounts/docs/OAuth2InstalledApp
