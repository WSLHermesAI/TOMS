> 英文原文：[15_FILE_SIZE_AND_HEADERS.md](../15_FILE_SIZE_AND_HEADERS.md)

# C++ 規則：檔案約 650 行，標頭檔只宣告型別名稱

**擁有者，2026-12-16：**每個檔案的上限約 650 行；太大的檔案要建立新資料夾，把物件拆開；標頭檔要簡化以加快編譯（其他標頭檔
不需要的東西藏起來，只以 `class` / `struct` 宣告，再到 cpp 裡 include）。一個檔案裡不允許放太多東西，應該做成可以重複使用的部分。

專案所有新寫和修改的 C++ 都要遵守（簡短版在 `CLAUDE.md`）。它和 [12_CPP_NAMING.md](12_CPP_NAMING.md) §8「一個功能是獨立的物件」
一起使用。

## 1. 上限

- **每個 `.h` 或 `.cpp` 約 650 行以內。** 多幾行沒關係；但不能在已到上限的檔案裡再加新的工作。
- **加程式碼之前先看長度。** 如果會超過上限，先拆檔案，再加。
- **例外：** 名稱清單（`text_keys.h`、`field_keys.h`）與第三方程式碼（`src/third_party/`、下載的函式庫、`AIGamestyle`）。

## 2. 太大的檔案怎麼拆

1. **找出它做的各項工作。** 有自己狀態或繪製的部分成為自己的類別，只建立一次，資料由外部給予（12 §8）。剩下的才依主題拆成檔案。
2. **建立以物件命名的資料夾**，放在公開標頭檔旁邊：

   ```
   systems/story/story_system.h            公開的標頭檔：留在原處，其他檔案的 #include 不用改
   systems/story/story_system.cpp          主要部分
   systems/story/story_system/             其餘部分
       story_talk.cpp  story_trial.cpp  story_village.cpp  ...
   ```

3. **私有標頭檔放在資料夾裡**，只有裡面的檔案可以 include（`core/map_objects/map_looks.h`、`core/game_scenario/scenario_parts.h`）。
4. **用功能替檔案命名**（`story_talk.cpp`），不要用 `part2.cpp`。
5. **超過約 80 行的函式也要拆**，拆成幾個函式或一個物件。

## 3. 標頭檔：只宣告型別，在 `.cpp` 裡 include

| 標頭檔怎麼使用這個型別 | 標頭檔裡寫 |
|---|---|
| 參數或傳回值、參考、指標、`std::unique_ptr` / `std::shared_ptr` | `class cX;` 或 `struct sY;` |
| 以值存放的成員、基底類別、預設參數、會用到內容的 inline 函式 | `#include` 它的標頭檔 |

- **共用的宣告清單：** `core/game_fwd.h`（遊戲的型別）與 `engine/json_fwd.h`（json，不含它的 24,000 行）。`game_fwd.h` 沒有的型別就加進去，
  `class` 或 `struct` 要和原本的宣告相同。
- **用 `std::unique_ptr` 存放只宣告型別的類別：** 解構子在標頭檔宣告，寫在 `.cpp`。
- **`cGame` 的系統就是這樣存放**（擁有者，2026-12-16）：`game_parts.h` 有 `std::unique_ptr`，旁邊是同名的參考，所以呼叫仍寫成
  `m_oBattleSys.f_X()`。`game_parts.cpp` 建立它們；`game_calls.cpp` 是 `cGame` 替外部轉給它們的呼叫。新的系統照同樣方式加，不以值存放。
- **系統的 `sData` 不可以保留常數（`static constexpr`）的參考**，要存數字本身。編譯器可能給的是暫時的複本，參考就會指向失效的記憶體。
- **每個 `.cpp` 自己 include 用到的東西**，不依賴別的標頭檔帶進來。
- **不要有「包含一切」的標頭檔。** `game_types.h` 就是這種，已經移除，不要再加回來。

```cpp
// battle_ui.h
#include "game_fwd.h"
class cBattleUi {
public:
    void f_Build(toms::sUiState& l_oUi);   // 這裡只用到名稱
};

// battle_ui.cpp
#include "battle_ui.h"
#include "ui_state.h"                      // sUiState 的內容
```

## 4. 拆完之後

1. 把新檔案加進 CMake 清單（`src/game/CMakeLists.txt`、`src/core/engine/CMakeLists.txt`、`src/engine/CMakeLists.txt`）。
2. 執行 `tools\build.cmd`，再執行 `tools\test.cmd`。顯示「NOT MAPPED」的檔案要在 `tools/test_select.py` 加規則；樣式也要符合
   資料夾：用 `story_system*`，不是 `story_system.*`。
3. 執行 `python tools/naming/check_names.py`。
4. 修正提到舊檔名的註解與文件。
5. **單純搬移不改變行為。** 大的搬移要把之前的版本也建置出來比較：相同測試場景的截圖，以及相同亂數種子的 `--sim` 攀塔。

## 5. 目前狀況（2026-12-16）

`src/core`、`src/game`、`src/engine`、`src/editor` 都符合規則。最長的程式檔是 `touch_play.cpp`（663 行）。

| 拆開的檔案 | 拆到 |
|---|---|
| `gltf_model`、`gltf_physics` | `engine/gltf/` |
| `anim_clip`、`anim_player` | `engine/anim/` |
| `particle_fx` | `engine/particle/` |
| `bgfx_renderer`、`gltf_renderer` | `src/engine/src/` 裡同名的資料夾 |
| `main_sdl`、`game_session`、`game_ui` | `src/game/src/` 裡同名的資料夾 |
| `game_ui_system` | `game_ui_system/`：`cBattleUi`、`cTouchPlayUi`、`cTitleUi`、`cScreensUi`、`cSystemPageUi`、`cPlayerMenuUi` |
| `battle_system`、`story_system`、`walk_view3d`、`auto_pilot`、`map_objects`、`game_scenario` | 同名的資料夾 |
| `bed_window`（戰鬥編輯器） | `src/editor/src/bed_window/`：`cBattleData`、`cMonsterList`、`cBattleBar`、`cSetupsBar`、`cGrowthCalculator`，以及每個分頁一個物件 |
| `bed_play_tools` | `bed_play_tools/`：重播列，以及重播、調整、自動掛機分頁 |
| `bed_symbols`、`uied_window` | `src/editor/src/` 裡同名的資料夾 |

重建 `toms_game` 的時間，各量一次：

| 之後 | 之前 | 現在 |
|---|---|---|
| 改 `game.h` | 23 秒 | 15 秒 |
| 改 `menu_state.h` | 23 秒 | 20 秒 |
| 改 `battle_system.h` | 23 秒 | 21 秒 |
| 所有 core 與 game 的 `.cpp` | 38 秒 | 42 秒（檔案變多） |

同一天，`cGame` 的十個系統改用指標存放。重建全部（含編輯器）的時間，各量兩到三次：

| 修改之後 | 以值存放 | 用指標 | 編譯的檔案 |
|---|---|---|---|
| `battle_system.h` | 30 秒 | 17 秒 | 63 → 35 |
| `game_ui_system.h` | 29 秒 | 15 秒 | 56 → 28 |
| `story_system.h` | 28 秒 | 15 秒 | 56 → 26 |
| `floor_rules.h` | 28 秒 | 15 秒 | 55 → 26 |
| `game_art.h` | 30 秒 | 15 秒 | 60 → 24 |
| `walk_view3d.h` | 27 秒 | 12 秒 | 52 → 19 |
| `game.h` | 24 秒 | 25 秒 | 41 → 42 |
