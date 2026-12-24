> 英文原文：[13_OPEN_DECISIONS.md](../13_OPEN_DECISIONS.md)

# 13 — 待決事項：負責人還沒決定的事

**2026-12-24 用決定規劃清理過這份清單**（[16](16_DECISION_PLAN.md)）：大問題由負責人回答，其餘由負責人授權 Claude 決定。這裡只剩幾題，
細節在每列連結的文件中。

**運作方式**（專案規則，`CLAUDE.md`）：

1. 新的未決問題在這裡加一列，**回答**留空。**預設**是沒人決定時的狀況，**建議 (Yours)** 是 Claude 的建議。
2. **您**可以直接寫回答（本檔或英文版都可以，用什麼字句都可以），或是請 Claude 執行決定規劃。
3. **回答**空白就是還沒決定。不清楚的會再問您。
4. 回答都清楚後，Claude 會問您要不要開始做，得到您同意才開始。
5. 決定後的列會從這裡移除，答案寫進它連結的文件。

## 1. 特意留著的

Q22 和 Q25 需要帳號，也可能要花錢，等開始做下載功能時再決定。Q177 只有您能回答。Q31 您說過，其餘的等故事塔完成後再決定。

| 問題 | 預設 | 建議 (Yours) | 回答 (Answer) | 位置 |
|---|---|---|---|---|
| **Q31 刷寶：** 獨立模式，還是塔的最後一層以下？能自動玩嗎？ | 未製作，等您決定 | 從 hub 進入的獨立模式，可開關自動戰鬥 | a new mode, no story only a tons of monster in the tower higher levle monster get stronger。（12-18）完成故事塔後才加入並可選擇；其餘之後再決定 | [14](../../gameplay/zh_TW/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q22 測試情境：** 放在哪裡共用（雲端儲存、Google Drive、自己的伺服器）？ | 未製作，等您決定 | 雲端儲存（R2） |  | [09](../../gameplay/zh_TW/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q25 DLC：** 用我們的儲存空間還是商店的 DLC？付費或免費？ | 未製作，等您決定 | 我們的儲存空間，先免費 |  | [09](../../gameplay/zh_TW/09_DOWNLOADS_AND_DLC.md) §7 |
| **Q177 參考的其餘部分：** 文字在第 1 步（閃避）就斷了。請再傳第 2–5 步與 UI 部分？ | §9.3 收錄目前收到的 | 請傳 |  | [32](../../gameplay/zh_TW/32_CARDS_SKILLS_AND_UNLOCKS.md) §9.3 |

## 2. 您想先試玩的

| 問題 | 預設（遊戲現在的做法） | 建議 (Yours) | 回答 (Answer) | 位置 |
|---|---|---|---|---|
| **Q216 沒有頭目的寶箱樓層：** F40、F45、F50、F55、F60、F65 沒有頭目（沒有 "bossTier"）。打倒誰才出現寶箱？ | 那層 HP 最高的怪物（地圖上的那一隻：石像、惡魔、冰史萊姆、雪怪、長毛象、惡魔守衛） | 維持現狀，等那些樓層有頭目 | （12-18）目前這樣可以；您測試後再決定 | [14](../../gameplay/zh_TW/14_WEAPON_PLAY_AND_LOOT.md) §5 |
| **Q222 F20 以上的戰鬥大多一下就打完：** 每一下武器攻擊已經 ×0.45（`damageFormula.weaponScale`），自動遊玩到 F35，F20 以上大多數戰鬥主角仍然打一下就結束（主角攻擊力長得比怪物 HP 快）。要改嗎？ | 維持現狀 | 先測試；如果太簡單，提高 F20 以上怪物的 HP（依樓層區段乘一個倍數），而不是再降低 weaponScale（那會讓 F15 太危險） | （12-20）您之後再測 | [34](../../gameplay/zh_TW/34_AUTO_PLAY_AND_BALANCE.md) |

## 3. 不是問題，但在等您

| 事項 | 預設 | 建議 (Yours) | 回答 (Answer) | 位置 |
|---|---|---|---|---|
| **您對調整後英雄外觀的判斷**（弓、劍、法杖） | 等您 | — | | `Build/art_out/hero_*/gif/`、[20](../../engine/zh_TW/20_CHARACTER_ART.md) §5 |
| **怪物美術：** 概念圖與選用結果。`tools/art/make_monster_concepts.py`（16 隊共 48 隻）已在 git 裡 | 等您 | — | | `Build/art_out/monster_concepts/teams.png` |
| **在遊戲中試玩法**，並說說手感 | 等您 | — | | [15](../../gameplay/zh_TW/15_BATTLE_REVAMP.md)、[16](../../gameplay/zh_TW/16_SKILLS_AND_PLAYS.md) |
| **`tools\test.cmd all`：** C++ 改名後還沒執行；大部分測試被關閉 | 等您 | — | | [08](08_TESTS.md) |
| **`smoke.battle` 參考圖：** 等您滿意戰鬥畫面後再製作 | 等您 | — | | [08](08_TESTS.md) |
| **開聲音玩特殊攻擊**（苔蛙、F01-F10 頭目）：3.5 秒蓄力、吼叫、1.6 秒擊倒、頭目數值；都在 `battle.json` `feelFx` `"specialAttack"` 和 `enemies.json` | 等您 | — | | [21](../../gameplay/zh_TW/21_BATTLE_3D.md) §8 |
