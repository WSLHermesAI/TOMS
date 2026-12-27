> 英文原文：[12_CPP_NAMING.md](../12_CPP_NAMING.md)

# 12 — C++ 命名：每個變數的名稱都標明範圍與型別，每個函式以 `f_` 開頭，每個型別以 `c`/`s`/`e` 開頭

擁有者（2026-11-02）：每個變數的名稱都說明它在哪裡、是什麼型別。

```
<範圍>_<型別><名稱>
```

- **範圍：** `m_` 成員、`l_` 區域、`g_` 全域（§1）；
- **型別：** 代表型別的小寫短前綴（§2）；
- **名稱：** 名稱本身，以大寫字母開頭（UpperCamelCase）。

```cpp
struct sLook {                              // struct：s（§3b）
    std::string m_strBase;                  // 成員，string
    std::map<std::string, sLookState> m_mapStates;
    const LookState* f_Find(const std::string& l_strState) const;   // 函式：f_
};
int g_iFrameNo = 0;                         // 全域，int
void cGame::f_PopDamage(int l_iDmg, int l_iWho) {
    const bool l_bBig = l_iDmg > 100;       // 區域，bool
    auto l_fnShow = [this, l_iDmg](float l_fDelay) { /* ... */ };
}
```

函式（§3）以 `f_` 開頭，接著是大寫開頭的名稱：`f_PopDamage`、`f_LoadBattleRig`。型別（§3b）以 `c`（class）、`s`（struct）
或 `e`（列舉）開頭：`cGame`、`sLook`、`eKey`。

## 1. 範圍

| 前綴 | 變數在哪裡 |
|---|---|
| `m_` | class 或 struct 的資料成員，不論 public 或 private、static 與否，包含純資料的 struct |
| `l_` | 函式或 lambda 之內：函式參數、區域變數、lambda 參數、迴圈變數、結構化綁定、static 區域變數 |
| `g_` | 任何函式與 class 之外：命名空間範圍、檔案範圍（匿名命名空間或 `static`）、`extern` |

常數依所在位置取前綴：`static constexpr` 成員是 `m_`（`kBarCooldownMs` 改為 `m_iBarCooldownMs`）；命名空間範圍的常數是 `g_`。

## 2. 型別

| 前綴 | 型別 |
|---|---|
| `b` | `bool` |
| `i` | `int`、`short`、`long` |
| `i8` `i16` `i64` | `int8_t`、`int16_t`、`int64_t`（以及 `long long`） |
| `u` | `unsigned`、`uint32_t` |
| `u8` `u16` `u64` | `uint8_t`、`uint16_t`、`uint64_t` |
| `n` | `size_t`（大小、數量、容器的索引） |
| `f` | `float` |
| `d` | `double` |
| `c` | `char` |
| `str` | `std::string` |
| `sv` | `std::string_view` |
| `psz` | C 字串：`const char*`、`char*`、存放文字的 `char` 陣列（`const char g_pszName[] = "..."`） |
| `v` | `std::vector` |
| `arr` | `std::array`、C 陣列 |
| `map` | `std::map`、`std::unordered_map` |
| `set` | `std::set`、`std::unordered_set` |
| `list` | `std::list` |
| `dq` | `std::deque` |
| `pair` | `std::pair` |
| `tup` | `std::tuple` |
| `opt` | `std::optional` |
| `p` | 原始指標（不論指向什麼型別） |
| `sp` | `std::shared_ptr` |
| `up` | `std::unique_ptr` |
| `wp` | `std::weak_ptr` |
| `fn` | `std::function`、存在變數中的 lambda、函式指標 |
| `it` | 迭代器 |
| `e` | 列舉值或 `enum class` 的值 |
| `j` | `nlohmann::json` |
| `v2` `v3` `v4` | `glm::vec2`、`glm::vec3`、`glm::vec4`（以及 `ivec` / `uvec`） |
| `mat3` `mat4` | `glm::mat3`、`glm::mat4` |
| `q` | `glm::quat` |
| `o` | 其他任何 class 或 struct 的物件（`Clip`、`Player`、`Quad`……） |

- **參考**取它所參考型別的前綴（`const std::string& l_strName`）。
- **`auto`** 取它所代表型別的前綴。
- 表中沒有的型別：選一個小寫短前綴，先加入這張表，再使用。

## 3. 函式：`f_`

擁有者（2026-11-02，第二條規則）：每個函式的名稱以 `f_` 開頭，接著是大寫開頭的名稱。

| 種類 | 範例 |
|---|---|
| 自由函式 | `toms::anim::f_Placement(...)` |
| 成員函式，不論 static 或 virtual 與否 | `cGame::f_LoadBattleRig()`、`cFighterView::f_Play(...)` |
| 匿名命名空間或 `static` 的函式 | `f_DropCrumbs(...)` |

不加型別前綴：`f_` 已表示它是函式（**存放**函式的變數是 `l_fn...` / `m_fn...`）。

以下保留原名，因為語言或函式庫依名稱呼叫它們：
- 建構式、解構式、運算子（`operator==`、轉型運算子）；
- `main` 與平台的進入點（`SDL_AppInit`、`android_main`、JNI 的 `Java_...` 函式）；
- 覆寫第三方類別的 virtual 函式（`bgfx::CallbackI::screenShot`、RmlUi 的介面）：名稱由基底類別決定；
- 依名稱尋找的函式：`to_json` / `from_json`（nlohmann::json）、`begin` / `end` / `size`（range-for 與標準函式庫）、`swap`、
  `hash` 特化。

## 3b. 型別：`c`、`s`、`e`

擁有者（2026-12-05，第三條規則）：每個型別的名稱以代表其種類的小寫字母開頭，接著是大寫開頭的名稱。

| 種類 | 前綴 | 範例 |
|---|---|---|
| `class`（含 class 樣板） | `c` | `class CueTrack` → `cCueTrack`、`cGame`、`cFighterView` |
| `struct`（含 struct 樣板） | `s` | `struct CueTiming` → `sCueTiming`、`sLook`、`sCombatState` |
| `enum` / `enum class` | `e` | `enum class Key` → `eKey`、`enum MyEnum` → `eMyEnum` |

- **由關鍵字決定**，不看型別內容：有成員函式的 `struct` 仍是 `s`。
- **巢狀型別也一樣：** `cGame::sLogEntry`、`sCombatState::sFoe`、`sCombatState::sSkillRun::ePhase`。
- **snake_case 的名稱**在前綴之後改成 UpperCamelCase：`struct ma_engine_wrapper` → `sMaEngineWrapper`。
- **已符合的名稱不變**（`c`/`s`/`e` 後接大寫字母或數字）。
- **以下保留原名：**
  - 型別別名（`using Json = ...;`、`typedef`）、union、樣板參數（`template <class T>`）、命名空間；
  - 列舉值（`eKey::Up`），依列舉自己的風格；
  - 第三方型別，以及函式庫依名稱尋找的：`std::hash<...>` 特化、Qt 的基底類別（`QWidget`）、函式庫型別的前置宣告
    （`namespace Rml { class Context; }`）。
- **寫出型別名稱的字串跟著改：** Qt 樣式表以 C++ 類別名稱選取（`"cFloatTitle, QWidget { ... }"`）。物件名稱
  （`setObjectName("AnimProblemsDock")`）不是型別名稱，保留不變，因為存下的視窗配置使用它們。
- **變數不採用型別的前綴：** 物件仍是 `o`（`sLook l_oLook`），列舉值是 `e`（`eKey l_eKey`），見 §2。

## 4. 這些規則不改變的東西

- **絕不更動第三方程式碼：**
  - `src/third_party/`（json、miniaudio、stb、tweeny）；
  - CMake 下載的函式庫（`cmake/TomsDependencies.cmake`：bgfx、SDL3、glm、imgui、RmlUi、cgltf、freetype、JoltPhysics）；
  - `AIGamestyle` 子模組。
- **不是變數、函式或型別的名稱：** 列舉值、命名空間、巨集、型別別名與樣板參數維持目前的風格。
- **由外部決定的名稱：** JSON 檔中的鍵與資料使用的名稱維持不變（只改存放它們的 C++ 變數名）。第三方型別的成員（例如
  `bgfx::Init`）保留原名。
- **其他語言：** Python 腳本與 shader 維持各自的風格。工具產生的程式碼（例如 `tools/make_res_keys.py` 產生的 `res_keys.h`）
  遵守這條規則，並修改產生器讓它這樣寫出。

## 5. 狀態

- 2026-11-02：規則寫成（先是變數，再是函式）。
- 2026-11-02：**專案所有的 C++ 已轉換**（擁有者：「make this project's c++ files to match my rule」）：417 個檔案、約 19.1 萬
  個名稱（4.24 萬個宣告），用 §6 的工具完成。第三方程式碼未更動。Windows 建置（遊戲、引擎、編輯器、工具、測試）沒有錯誤；
  20 個遊戲情境與動畫編輯器的無介面檢查照常執行。Web 與 Android 的程式碼（`#ifdef __EMSCRIPTEN__` / `__ANDROID__` 之內）
  依各自的解析改名，但沒有建置（Web 與 Android 只在擁有者要求時建置）。
- **保留的名稱**（367 個宣告）：覆寫第三方 virtual 函式的（Qt 的 `paintEvent`、RmlUi 的 `LoadTexture`、Jolt 的
  `OnContactAdded`、bgfx 的回呼）、依名稱尋找的（`begin`、`end`、`size`、`swap`、`to_json`、運算子、`main`）、JavaScript
  呼叫的 `extern "C"` 函式（`jsFlushSave`……），以及巨集宣告的（單元測試的 `TOMS_TEST` 函式、Qt 的 moc 程式碼）。改名工具的
  報告列出全部（`Build/naming/report.txt`）。
- **沒有改的：** 提到舊名稱的註解與文件（註解中的 `loadBattleRig` 現在是 `f_LoadBattleRig`）。
- 2026-12-05：**專案所有型別已改名**（§3b；擁有者：「only apply to game/editor generated code nothing about third party」）：
  869 個型別（205 個 class、568 個 struct、96 個列舉），約 450 個檔案，用 `tools/naming/rename_types.py` 完成，包含 Qt 編輯器
  的類別。保留：專案只宣告的 45 個名稱（Qt 的類別、`Rml::Context`……）。工具之後手動修正（libclang 沒有給出型別參照）：
  解構式名稱（`~cNode`）、`using` 宣告（`using toms::anim::sNode;`）、成員指標的類別（`std::string sUiBattle::*`）、樣板的
  前置宣告（`sConv`）、只在 Debug 編譯的 `leak_check.cpp` 中的建構式樣板與 `alignas(...)`，以及一個 Qt 樣式表選擇器。
  Release 與 Debug 建置沒有錯誤。註解與文件保留舊的型別名稱。

## 6. 工具：tools/naming/rename_cpp.py

```
pip install libclang                                   （一次；Python 綁定）
python tools/naming/rename_cpp.py plan                 Build/naming/plan.json + report.txt（約 1 分鐘）
python tools/naming/rename_cpp.py apply                套用計畫
```

- 它用 libclang（Visual Studio 的 clang 22；Android 用 NDK 的 clang 18）讀每個 C++ 檔，各用自己的編譯參數，來自
  `Build/windows-release`、`Build/web-release-windows`、`Build/android-debug` 與 `Build/atlas-web`
  （`ninja -C Build/atlas-web -t compdb`）。
- 每個宣告與它的所有參照以 clang USR 找出（樣板的具現化以樣板在原始碼中的位置對應）；新名稱來自它的範圍與實際型別。樣板內
  clang 無法解析的名稱依名稱對應，只在安全時才改。
- **當作檢查器：** 在遵守規則的程式碼上，`plan` 幾乎找不到要改的（轉換後：9 個，都是誤報，在一個 Web 專用檔，它的解析缺一個
  標頭檔）。寫了大量新程式碼後執行一次。
- **只在 Debug 的程式碼：** `assert(...)` 的內容與 `#ifdef _DEBUG` / `#ifndef NDEBUG` 區塊只在 Debug 參數下存在。這類檔案用
  `TOMS_NAMING_WIN_DB=windows-debug` 執行（`--only <檔案>`）；轉換後 `leak_check.cpp`（只在 Debug）就是這樣改名，並以 Debug
  建置檢查（`tools\build.cmd windows-debug`）。
- STL allocator 的 `allocate` / `deallocate`（成員）保留原名：容器依名稱呼叫它們。
- **Web 與 Android 的程式碼：** Web 與 Android 的解析涵蓋每個檔案（平台程式碼也由專案自己的巨集選擇，例如 `TOMS_GAMMA_SPACE`），
  並使用 emscripten 的 clang 標頭檔（`wasm_simd128.h`）。只有 Linux 或 macOS 會編譯的程式碼沒有任何建置會解析：轉換後以掃描
  非 Windows 分支（`#ifdef _WIN32` 的 `#else`、`__linux__`）找出舊名稱並手動修正（2026-11-02，擁有者的 Web 建置：`rml_ui.cpp`、
  `bgfx_renderer.cpp`、`bgfx_host.cpp`、`save_system.cpp`、`game_skills.cpp`、`job_system.cpp`、`stage_save.cpp`、
  `gltf_viewer`、`anim/qt/Main.cpp`）。
- 它做不到、由手動完成的（`Build/naming/postfix.py`，本機）：被許多類別使用的巨集內容中的名稱（`TOMS_OBJECT` 的 `f_Type`、
  `f_StaticType`），以及少數經由泛型 lambda 存取的成員。
- **只差大小寫的兩個名稱**會變成同一個（`setName` 與 `SetName` 都是 `f_SetName`）。`Node` 的 `name()`/`setName()` 原本只呼叫
  `Object` 的 `Name()`/`SetName()`，改名後會呼叫自己；已刪除。報告的衝突段落只檢查同一個範圍；類別與其基底類別要手動檢查。

### 6b. 型別：tools/naming/rename_types.py

```
python tools/naming/rename_types.py plan [--only <路徑的一部分>]   Build/naming/types_plan.json + types_report.txt
python tools/naming/rename_types.py apply                          套用計畫
```

- 與 `rename_cpp.py` 相同的 libclang 設定（它的編譯資料庫、專案與第三方的劃分）。專案**定義**的型別依 §3b 改名，連同每個
  參照（型別參照、樣板參照、建構式與解構式名稱）；只有宣告的型別（函式庫型別的前置宣告）保留。
- 報告列出改名、保留的名稱與原因、衝突（同一範圍內兩個型別變成同一名稱：沒有），以及沒有任何建置解析的專案檔案。
- **當作檢查器：** 程式碼符合 §3b 時，`plan` 不會改任何名稱。新增型別之後執行；Debug 專用的程式碼加上
  `TOMS_NAMING_WIN_DB=windows-debug`。
- **`apply` 之後要建置檢查：** §5 列出的情況（解構式、`using` 宣告、成員指標、樣板的前置宣告、字串）工具不處理，由編譯器找出。

## 7. 不寫死名稱：用常數，或由資料提供

擁有者，2026-11-26：遊戲程式碼不以字串直接寫出名稱。凡是與資料或 UI 共用的名稱，都是常數，來自
`src/core/game/core/` 的四個標頭檔之一：

| 標頭檔 | 內容 | 產生方式 | 例子 |
|---|---|---|---|
| [res_keys.h](../../../src/core/game/core/res_keys.h) | 檔案，依 `assets/media/resources.json` 的鍵值 | 自動產生：`python tools/make_res_keys.py` | `toms::key::g_pszSfxBossIntro`，不寫 `"sfx.boss_intro"` |
| [text_keys.h](../../../src/core/game/core/text_keys.h) | 一行文字，依 `assets/data/text.json` `"strings"` 的鍵值 | 自動產生：`python tools/make_text_keys.py` | `f_Tr(toms::BATTLE_TEXT::g_pszWordParry)`，不寫 `f_Tr("battle.word_parry")` |
| [field_keys.h](../../../src/core/game/core/field_keys.h) | 資料檔的欄位（battle.json、存檔、情境檔、遊戲寫出的 glTF、文字的 `{placeholder}`） | 手寫，依名稱排序 | `l_jJ.value(toms::field::g_pszDark, 0.85f)`，不寫 `value("dark", 0.85f)` |
| [ui_names.h](../../../src/core/game/core/ui_names.h) | UI 檔使用的名稱：資料模型與綁定、.rml 以 `act('...')` 送出的事件、元素 id 與選擇器、程式加在繪製物上的 RCSS class | 手寫，依名稱排序 | `toms::ui::g_pszStagePick`，不寫 `"stage_pick"` |
| [game_names.h](../../../src/core/game/core/game_names.h) | 程式使用的其他名稱，每類一個命名空間：`toms::state`（狀態與片段）、`battle_event`、`moment`、`pop_style`、`story_action`、`gesture`、`key_prefix`（`"story."` + id）…… | 手寫 | `toms::state::g_pszPower`，不寫 `"power"` |

**新名稱放進該區域自己的小標頭**（2026-12-27；[17_BUILD_SPEED.md](17_BUILD_SPEED.md) §3）：`src/core/game/core/names/<區域>_names.h`，資料欄位、UI 名稱和其他名稱都一樣。
上面三個手寫的標頭保留原有內容；修改其中一個，幾乎所有檔案都要重新編譯。

兩個自動產生的標頭檔跟著來源檔：在 resources.json 或 text.json 新增、改名或移除鍵值後，執行對應的指令碼
（過期時 `unit.res_keys_test` 與 `data.text_keys_up_to_date` 會失敗）。被移除的鍵值，程式中用到它的地方就無法編譯。
同一段文字屬於兩類就是兩個常數（跳字的 `"hit"` 樣式不是戰鬥事件 `"hit"`）。只有資料使用的名稱不需要常數（武器資料指定的片段）。

text_keys.h 依鍵值的第一段分組，每組一個命名空間，讓 IDE 一次列出同組的文字：`battle.word_parry` 是
`toms::BATTLE_TEXT::g_pszWordParry`，`item.potion_blue.name` 是 `toms::ITEM_TEXT::g_pszPotionBlueName`，所有 `ev_...` 鍵值（事件文字）都在 `toms::EV_TEXT`。

```cpp
f_FoeLook(l_iFoe, toms::state::g_pszPower);                  // 不寫 f_FoeLook(l_iFoe, "power")
f_PopWord(m_oLocale.f_Tr(toms::BATTLE_TEXT::g_pszWordParry), -1, toms::pop_style::g_pszParry);
if (l_strName == toms::ui::g_pszStagePick) { ... }           // .rml 仍寫 act('stage_pick')
```

新名稱：先在對應的標頭檔加一行（或執行產生器），再使用。

**仍是字串的：** 記錄與錯誤訊息，以及顯示的文字（`"x3"`）。檢查程式分不出來的行，加上註解 `// name-ok`。

**檢查：** `python tools/naming/check_names.py`（測試 `lint.game_names`，任何遊戲 C++ 變更時 `tools\test.cmd` 都會選到）
列出（註解除外）：在讀寫欄位處以字串寫出的欄位（`.value("k"`、`["k"]`、`->contains("k")`、`f_Str(l_jA, "k")`、
`{"k", v}` 配對、`f_TrParam(text, "k", v)`）；交給 RmlUi 的字串（`RegisterMember`、`Bind`、`GetElementById`、
`IsClassSet`……）；等於 game_names.h、text_keys.h 或 res_keys.h（其 `key` 命名空間）中名稱的字面值；以及在 UI 程式
（`game_ui.cpp`、`game_ui/ui_model_*.cpp`）中等於 ui_names.h 名稱的字面值。不在任何標頭檔裡的名稱抓不到：程式第一次需要時就加進去。

**已完成（2026-11-26）：** 戰鬥、地圖物件、任務、事件、樓梯、劇情動作、手勢；所有資料欄位（約 770 個）、程式指定的所有文字鍵值
（約 320 個）、UI 名稱（約 350 個）、以字串寫出的音效鍵值。**尚未：** 少數資料與程式共用、仍以字串比對的名稱（`game_scenario.cpp`
中 "talk" 以外的場景名稱、條件類型如 `"runFlagSet"`、組合文字鍵值時的 `".title"` / `".desc"` 結尾），以及欄位的預設數值
（上例的 `0.85f`）：docs/project/13 詢問數值的部分；名稱在各區域下次變更時移入 `game_names.h`。

## 8. 一個功能是獨立的物件，不再加進 `cGame`

擁有者（2026-12-07）：「game_walk3d.cpp please make mini map has its own object(class) not implement in cGame, make a rule
for if function is too big make it as a object and most function should seprate from cGame it should be a independ object
but can get/set data from event or in new object timing(object may only new once by can dymanic assign data)」

- **一個功能有自己的類別，** 不是 `cGame` 的成員函式：任何有自己的狀態、設定或繪製的東西（面板、地圖、系統、AI），以及
  **任何超過約 80 行的函式**。它放在所屬區域的資料夾（`src/core/game/systems/<類別>/`、`.../ui/`……），依 §3b 命名（`cMiniMap`），
  有自己的 `.h` / `.cpp`。
- **`systems/` 依類別分資料夾**（擁有者，2026-12-07）：`battle/`（戰鬥的規則與狀態）、`plays/`（攻擊怎麼玩：連擊、觸控、
  提示、圖形、武器玩法）、`hero/`（玩家的屬性、道具、裝備、武器、技能、卡片）、`floor/`（走樓層：遊蕩者、逃跑的怪物、樓梯、
  佔格、獎勵小遊戲）、`story/`（劇情、對話、任務、結局、這一輪的狀態）、`tower/`（攀塔、章節、村莊）、`ui/`（畫面上的工具：
  小地圖、第一人稱箭頭、Debug：gameplay、玩家選單的規則）。檔案與它的 `_test.cpp` 放在同一個資料夾；新的資料夾要加進
  `src/game/CMakeLists.txt` 裡 `toms_core` 的 include 資料夾。
- **只建立一次，資料由外部給予。** 遊戲建立它一次（`cGame` 的成員，或由它擁有），不會每格或每層重新建立。會變的東西
  指定給它：一格的資料（`sMiniMapFrame`）、它的設定（`f_LoadLook`、`f_ApplySaved`）、setter。它在自己的時機做事
  （`f_Update`、`f_Build`、`f_Draw`）。
- **它不直接存取 `cGame`。** 它只讀被給予的東西，並透過事件告訴遊戲發生了什麼：給它的回呼（`f_SetOnRangeChanged`）或
  事件匯流排（`cEventBus`）。由遊戲回應（存檔、播放音效），除非那是物件自己的工作。
- **`cGame` 只負責串接：** 建立物件、把資料交給各物件、回應它們的事件。剩下的函式保持簡短。
- **不需要遊戲的測試：** 不靠 `cGame` 就能執行的物件要有單元測試（`unit.mini_map_test`），並在 `tools/test_select.py`
  加一條規則。
- **現有的程式碼：** `cGame` 在它的 `.cpp` 檔裡有 473 個函式（約 11,000 行；移出下面的物件之前是 504 個），其中 26 個超過
  80 行（最長的 `f_BuildUiState`，677 行）。**現在就移出，
  變成節點**（擁有者，2026-12-07：「game.h 太長……讓每個物件控制自己的東西」）：每段玩法（title、main、stage、battle、
  疊加層）都變成一個節點，擁有自己的系統、狀態與資源（[14_GAME_NODES.md](14_GAME_NODES.md)）；主畫面是第一個。
- **第一個：** 小地圖 `toms::cMiniMap`（`src/core/game/systems/ui/mini_map.h`，2026-12-07；docs/gameplay/29 §3b）。`cGame`
  保留 `m_oMiniMap`、`f_MiniMapFrame`（交給它的樓層資料）與 `f_SaveMiniMapNow`（回應它的範圍事件）。
- **第二個：** 系統 > 除錯：遊戲，`toms::cGameplayDebug`（`src/core/game/systems/ui/gameplay_debug.h`，2026-12-07）：視角的設定
  （第一人稱鏡頭、主角、透視牆、迷霧）、來自 `stage3d.json` 的預設值、Save（只存改變的）與 Set all to default，以及它的視窗。
  `cGame` 從它讀取設定、自己切換視角時告訴它（`f_NoteView`），並在 `f_SetUpGameplayDebug` 中回應它的事件（選擇的視角、跳到某層、
  顯示 / 忘記這層）。約 300 行離開了 `cGame`。
- **第三個：** 第一人稱視角的畫面箭頭 `toms::cFpPad`（`src/core/game/systems/ui/fp_pad.h`，2026-12-07；docs/gameplay/29 §1）：
  六個按鈕、它們的亮起、按住的步行箭頭，以及繪製。`cGame` 交給它畫面大小（`f_FpPadScreen`），並回應它的走一步與轉向事件
  （在 `f_LoadStage3D` 中設定）；主程式仍呼叫 `f_FpPadAction`（按鍵讓它的按鈕亮起）與 `f_FpPadHeldDir`，現在各只有幾行。
- **第四個：** 效能檢查器的視窗（F4）`toms::perf::cPerfWindow`（`src/core/engine/perf_window.h`，2026-12-07；docs/engine/25）：
  它的文字大小、數字與繪製，移出了 `cGameSession`。主程式每幀交給它 profiler；它的關閉按鈕透過事件（`f_SetOnClose`）關掉遊戲的設定。
- **第五個：** 怪物攻擊的節拍 `toms::cAttackMoment`（`src/core/game/systems/battle/attack_moment.h`，2026-12-07；docs/gameplay/27
  §2）：它的狀態（移出 `sCombatState`）、`battle.json` `"attackMoment"` 的規則、用自己的時鐘走的各階段、防禦與閃避滑動、
  怪物的姿勢、主角的步伐與畫面上的提示。遊戲用參數交給它需要的東西（`f_Start(怪物, 它的攻擊, 亂數, 減少特效)`、
  `f_Step(dt, 怪物已不在, 怪物倒下)`、`f_Guard(格擋毫秒)`、`f_BuildUi(畫面資料, ui)`），並在 `f_OnAttackMomentEvent` 回應它的
  事件（`f_SetOnEvent`：音效、手感、命中、結束）。game_moment.cpp 從 368 行變成 89 行。
- **第六個：** 玩家的數值，四個物件（2026-12-07）：`toms::cItemBook`（`item_book.h`，data/items.json：道具的種類、價格、
  數值、名稱；它的數值改變什麼）、`toms::cPlayerStats`（`player_stats.h`，data/stats.json：屬性、升級、狀態頁的草稿）、
  `toms::cWeaponLevels`（`weapon_levels.h`：每把武器的等級與經驗）與 `toms::cOwnedGear`（`owned_gear.h`：擁有與穿戴的裝備）。
  每個都由外部交給它玩家的數值與要用的定義（`m_oStats.f_GainExp(exp, m_iExp, m_iLv, attrs)`、`m_oGear.f_Equip(id, defs)`），
  並傳回改變了什麼；`cGame` 套用到玩家身上、播放音效並存檔。game_inventory.cpp 從 250 行變成 134 行，四個物件共用一個測試
  （`unit.inventory_objects_test`）。

## 9. 檔案大小與標頭檔

檔案約 650 行、標頭檔只宣告型別名稱：規則在 [15_FILE_SIZE_AND_HEADERS.md](15_FILE_SIZE_AND_HEADERS.md)。

## 2026-12-24 的決定

來自決定規劃（[project 16](16_DECISION_PLAN.md)）。

| 問題 | 答案 | 決定者 |
|---|---|---|
| **不寫死名稱：預設數值。** 程式中欄位的預設值（`value(toms::field::g_pszDark, 0.85f)`：battle.json 沒有 `dark` 時用 `0.85f`）。每個也改成具名常數，還是把所有預設值放進資料檔、程式裡不留？ | 數值放進資料檔；程式每個欄位只留一個安全的預設值。改到哪個檔案就順便做 | Claude |
