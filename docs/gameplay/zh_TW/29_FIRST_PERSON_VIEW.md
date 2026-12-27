> 英文原文：[29_FIRST_PERSON_VIEW.md](../29_FIRST_PERSON_VIEW.md)

# 29. 第一人稱視角（2026-11-30）

擁有者 2026-11-30：在英雄眼睛高度的 3D 視角，像早期的 3D 第一人稱走廊遊戲（「像圖片那樣的 3D 視角」），加上「四個方向箭頭按下就走」，
做成在遊戲除錯視窗中選擇的新視角模式。同日在 Windows 桌面版完成（網頁版與 Android 未測試）。用的是我們自己的樓層、外觀與精靈：
只有觀看的方式是新的。

## 1. 玩家的操作

| 輸入 | 俯視（和以前一樣） | 第一人稱 |
|---|---|---|
| 上（↑、W、畫面的 ↑ 箭頭） | 往北一格 | **往前**一格 |
| 下（↓、S、↓） | 往南一格 | **後退**一格（仍面向同一方向） |
| 左（←、A、←） | 往西一格 | 往他的**左邊側移**一格（仍面向同一方向） |
| 右（→、D、→） | 往東一格 | 往他的**右邊側移**一格 |
| 轉向（Q / E、畫面的 ↶ ↷ 按鈕） | （無） | **向左／右轉 90 度**（不移動） |
| 點地板 | 走到那裡 | 走到那裡；鏡頭保持原本的方向（可能側移或後退） |

- 按住箭頭會和以前一樣重複。**畫面上的箭頭也一樣**（擁有者 2026-12-05：手機上「按住就走，不要每步點一次」）：按下時走一步，
  220 ms 後每 110 ms 再走一步，和按住按鍵相同，直到手指放開（`Game::f_FpPadHeldDir`，由主程式加進按住的按鍵）。轉向仍是每按一次轉四分之一圈。
  `scenario.walk_pad_hold`。
- **只有玩家能轉動鏡頭**（擁有者 2026-11-30：「移動時請不要旋轉鏡頭，只讓玩家旋轉鏡頭」），用 **Q / E** 或兩個轉向按鈕。每一步
  （往前、後退、側移、點擊移動）都保持面向同一方向。左／右起初是轉向；擁有者同日：「加兩個按鈕來旋轉角度，左右按鈕應該是左右移動，
  不是旋轉」。
- 鏡頭在移動與轉向後緩緩跟上（不會跳）。
- **六個按鈕**只在第一人稱時出現在畫面右下角：十字形的四個移動（↑ 前、↓ 後、← → 側移），以及十字上方兩角、在 ↑ 旁邊的兩個轉向
  （底色稍藍、箭頭彎曲）。按一下就是一個動作；剛按下的那個會亮成金色一下。
- **數字鍵盤**（擁有者 2026-12-02：「鍵盤右邊的 1-9 鍵……套用到 UI」）：按鍵的位置和按鈕一樣。**8 / 2** 前進／後退，**4 / 6** 側移，
  **7 / 9** 向左／右轉；每個鍵都會讓對應的按鈕亮起。8 2 4 6 走方向鍵的路線，所以按住會重複（俯視時往北／南／西／東）；1、3、5 沒有
  按鈕，不做事。它們是 `Key::Kp1`..`Kp9`（上排數字鍵仍是 `Num1`..`Num9`，商店用）；情境中寫 `"kp1"`..`"kp9"`
  （`scenario.walk_numpad`）。
- **所有走路的按鍵都來自 `assets/data/keymap.json`**（擁有者 2026-12-02：「不要把按鍵寫死在遊戲 UI 按鈕上，做一個按鍵對應檔」），
  `"walk"` 區：每個動作（`forward`、`back`、`left`、`right`、`turnLeft`、`turnRight`；`toms::walk_action`）與它的按鍵名稱，目前是
  `up w kp8`、`down s kp2`、`left a kp4`、`right d kp6`、`q kp7`、`e kp9`。每個畫面按鈕屬於一個動作（`toms::sFpPadButton::m_pszAction`）；
  該動作的按鍵會讓它亮起（`Game::f_FpPadAction`）。由 `cControls` 保存；按鍵名稱是同一張表
  `f_KeyFromName`（game_session.cpp），和情境的 `"keys"` 共用；不認得的名稱會寫在 log（`[keymap] walk forward: no key named ...`）。
  2026-12-27 起，戰鬥、選單的按鍵和手把按鈕也在其中，玩家可以在「設定 > 操作設定」更改（[46](46_CONTROLS.md)）。
- 走進怪物會開始戰鬥、物品會被撿起、有鑰匙時門會打開：都和以前一樣。`f_MovePlayer` 不變，只改變箭頭的解讀方式
  （`Game::f_MoveByArrow`）。

## 2. 切換

兩種方式，都是測試開關。**用 Save 按鈕存檔**（擁有者 2026-11-30：「應該存檔，並加一個全部回到預設的按鈕」，接著「在遊戲設定加一個
存檔按鈕，按下存檔按鈕時儲存設定」）：除錯：遊戲視窗（或 F1）的改變立刻生效；按 **Save** 把視角、第一人稱鏡頭與迷霧寫入
`settings.json` 的 `"gameplayDebug"`（文字大小寫入 `"uiFontScale"`），遊戲啟動時再讀回。存檔前視窗顯示「(not saved)」；不存檔就關閉
視窗，改變只保留到這次遊戲結束。**Set all to default** 回到 `stage3d.json` 的數值、俯視與文字 x1.5（同樣要按 Save 才存檔）。`stage3d.json` 是預設檔，
`"gameplayDebug"` 是玩家自己的：**Save 只保存與 `stage3d.json` 不同的數值**（擁有者，2026-12-05：「it should have a default
setting file and if player change it create a player current setting not make hard code in the game」），所以之後
`stage3d.json` 的改變，玩家沒改過的數值都會套用；全部是預設值時它是空的。選了非預設的鏡頭位置時，只保存與該位置不同的數值。
鏡頭的數值只來自 `stage3d.json`（`toms::cGameplayDebug::f_CameraOfPlace`；缺少的會記錄在 log）。**Font size**（x0.75–x4；擁有者：「手機上字太小看不清楚」）
調整 ImGui 視窗的文字大小（另外會隨螢幕大小放大，2026-12-26，[12](12_UI_LAYOUT.md) §4.3）：視窗跟著變大、保持在畫面內，比畫面高時可捲動。效能檢查不保留（F4）。情境不論存了什麼都從 `stage3d.json` 的數值開始；情境的 `"gameplayDebug"` 代表已存的設定
（`scenario.walk_saved_debug`）。

- **選單 > 系統 > 除錯：遊戲** 在遊戲畫面上開啟一個視窗（ImGui；選單會關閉，讓開關的效果立刻看得到）。其中的 **View** 清單：
  「From above」（俯視）或「First person」（第一人稱）。該列顯示開／關；再按一次該列或按視窗的 X 即關閉。擁有者 2026-11-30 分幾步
  要求：先是設定中的一列，再來是獨立一頁（「把所有遊戲選項設定移到除錯遊戲」），最後是這個視窗（「用 imgui 視窗……因為遊戲需要看到
  發生了什麼」）。

  **這個視窗**（系統清單中在「設定」之後；`debug.json` 的 `systemDebugPage`）收納所有從設定移出的遊戲測試開關：**Jump to any floor**
  （跳到任一樓層）、**Perf checker (F4)**（效能檢查）、**View**（視角）、**第一人稱鏡頭**（§4）與**迷霧**（[28](28_STAGE_FOG.md)）。
  設定保留玩家自己的選項：語言、畫面風格、減少震動與閃光、戰鬥速度、3D 戰鬥、畫面範圍與（網頁版）下載格式。只有英文：ImGui 的字型
  沒有中文。點在視窗上只會交給視窗，不會傳到下面的選單或樓層。
- **F1 > View**：「From above」（俯視）或「First person」（第一人稱）（除錯視窗，`debug.json` 的 `f1DebugWindow`）。

情境以 `"viewMode": "firstPerson"` 指定，以 `"menu": {"tab": "system", "row": "debug"}` 把系統清單的游標放在該列，並以
`"expect": {"debugWindow": true}` 預期視窗開啟（視角：`"viewMode"`；鏡頭：`"cameras"`）。

切換時，樓層模型會以該視角的牆重新產生，若需要一點時間會顯示載入圓圈。

## 3. 第一人稱中的不同

- **牆比較高**（`wallHeight` 2 公尺，而不是 1 公尺），走廊高過英雄。樓梯爬到牆頂，它們的標誌與燈光也跟著上移。
- **精靈直立**（不往後傾），用自己的高度（`heights`：門 1.9 公尺、怪物 1.4 公尺、物品 0.6 公尺）。
- **英雄站在鏡頭前**（擁有者 2026-11-30：「3D 視角也請顯示角色」；起初他就是鏡頭、不畫出）：他的手繪戰鬥角色，直立，在鏡頭緩緩移動的
  位置（跟著鏡頭滑動，不會一格一格跳），**高 1.0 公尺**（`heroHeight`；這麼近 1.6 公尺會填滿畫面），在他那格中心**前方 0.25 公尺**
  （`heroAhead`），腳下有影子圓盤。鏡頭近於 0.8 公尺時他會淡出（0.45 公尺時消失：近鏡頭；背後緊貼著牆只在關閉透視牆時）。`showHero` 為 false：不畫出。
  除錯：遊戲 > First-person camera 有 **Show hero**、**Hero height** 與 **Hero ahead**（按 Save 存檔）。
- **擋住他的牆會半透明**（擁有者 2026-12-02：「鏡頭改變高度或後退距離時，若牆擋住角色的視線，讓牆半透明」）：在鏡頭到他身體中心的
  錐形內（他周圍 `heroHeight` × 0.65 公尺，往鏡頭變細；地板除外）的牆以 **alpha 0.5** 畫在他上面，讓他從牆中透出來，其餘的牆仍是實的。
  分兩次畫：樓層模型先略過錐形內（`fs_mesh.sc` 的 `u_seeThrough`），再由 `GltfRenderer::f_DrawSeeThrough` 只畫錐形內、混色、最後才畫
  （在英雄之後）。由 `f_Walk3DCamera` 設定；視窗中的 **See-through walls**，`stage3d.json` 的 `seeThrough` 與 `seeThroughAlpha`（0.5）。
  （起初是每隔一個像素不畫；擁有者要求真正的 alpha：「alpha 設為 0.5，不是 1」。）
  大小：`heroHeight` × 0.65 公尺 × **`seeThroughSize`**（2：擁有者 2026-12-02「放大 2 倍」），視窗中的 **See-through size** 滑桿
  （按 Save 存檔）。
- **迷霧**（[28](28_STAGE_FOG.md)）和俯視時一樣。4 格清楚、6 格消失，看起來就像走廊沒入黑暗；看過的格子會被記住。
- 名牌、畫面邊緣的樓梯徽章、地面記號：和以前一樣。

## 3a. 預設視角、門（2026-12-02）

- 擁有者：「讓 3D 視角成為預設」。**玩家一開始就是第一人稱**（`stage3d.json` firstPerson `"default": true`；「全部恢復預設」也回到它）。
  已存檔的選擇（除錯：遊戲視窗的 Save）仍優先。情境除非寫了 `"viewMode"`，否則仍從上方看。
- 「黃色的門在 3D 視角躺在地上」：**鑰匙門現在立起來**，站在格子中間、橫跨通道（東或西有牆或門時沿 x，否則沿 z），和牆一樣高，
  兩面都看得到（`Game::f_DrawWalk3DDoors`），兩種 3D 視角都是；不再畫在地上。

## 3b. 小地圖（2026-12-02）

擁有者：「3D 視角要有小地圖……所有怪物和物品都變成問號圖示，小地圖的範圍可以調整」。走路畫面中（俯視與第一人稱都有），畫面左上角的方形：

- **北方朝上**，英雄在中間：第一人稱時是指向他面對方向的箭頭，俯視時是一個點。
- **範圍：** 他四周各 `radius` 格（5：11 × 11）。**小地圖下方的 − 與 + 按鈕**（擁有者 2026-12-02）讓它小／大一格（1–15；
  按下的按鈕亮金色一下，到盡頭時變暗），立刻寫入 `settings.json`（`"gameplayDebug"` 的 `"miniMap"`，只有它：視窗的其他改變仍等 Save）。
  也可用 **除錯：遊戲 > Mini map / Mini map range**。點小地圖或它的按鈕不會走到後面的地板（`toms::cMiniMap::f_Press`）。
- **左端下方的開／關按鈕**（擁有者 2026-12-23）：3 × 3 方格圖示。按下後小地圖、− 與 + 都收起，只留這個按鈕，位置不變、變暗；
  再按一次就恢復。和範圍一樣立刻寫入 `settings.json`（`"miniMap"` 的 `"on"`）。關閉時，點原本小地圖的位置會讓英雄走過去。
  `scenario.walk_minimap_toggle`（`"miniMapOn": false`）。
- **地圖佔半個畫面**（擁有者 2026-12-27）：+ 旁邊的按鈕、M 鍵或手把的 X。寬螢幕分成左右，直螢幕分成上下：一半是地圖，一半是遊戲畫面。
  點地圖上的格子，英雄就會走過去，所以只看地圖也能玩。− 與 + 調整它自己的範圍（`"splitRadius"`，8）。再按一次就回到小地圖；
  選擇會保存。`scenario.walk_minimap_split`。
- **只顯示迷霧中看過的格子**（[28](28_STAGE_FOG.md)）：牆是淺石色、地面暗色，其餘暗色（沒有迷霧時全部顯示）。門是鑰匙顏色的橫條；
  樓梯是階梯加箭頭的圖示，金色往上、藍色往下（[45](45_CAMERA_LEVELS.md) §3）。
- **怪物、物品、人物與事件都有各自的圖示**（2026-12-26 起，之前是問號），還在霧中的較暗、過關後才顯示：見 [45](45_CAMERA_LEVELS.md) §3。門和格子一起畫。
- `stage3d.json` 的 `"miniMap"`：`on`、`radius`、`size`（邊長，設計像素：200）、`x`、`y`（左上角：16、120）、`alpha`（0.85）。
  由 `toms::cMiniMap`（`systems/ui/mini_map.h`，獨立的物件；docs/project/12 §8）在樓層精靈之後畫出；顏色是線性值，和精靈的混色方式一致。
  網頁與 Android 在 gamma 空間混色，所以在那裡由繪圖器轉換每個純色方塊的顏色（`f_SolidForScreen`，`color_space.h`；2026-12-23）：
  在這之前，網頁上的小地圖幾乎是黑的。同一天：站在 3D 場景中的精靈（怪物、物品、戰鬥角色）在網頁上顏色偏淡，因為被轉換了兩次；
  `fs_mesh.sc` 現在先把圖集解碼（`u_uvRotation.y`），和桌面版一致。
- `scenario.walk_minimap`：F01 第一人稱，轉向並走三步後；`"miniMapMarks": [2, 2]`，畫出的已看過東西數。`scenario.walk_minimap_zoom`：按 + 兩次、− 一次：`"miniMapRadius": 6`，英雄仍在原地。

- **走過的格子是綠色**（擁有者 2026-12-02：「小地圖把走過的格子標成綠色，讓玩家知道該往哪走」）：英雄站過的每一格，每層各自記錄
  （`Game::m_mapWalked`，每格 `f_MarkWalked`），存在存檔中（`"walked"`，和迷霧相同的文字格式），新遊戲或轉生時清除。顏色：
  `stage3d.json` miniMap 的 `"walkedColor"`（線性）。測試：`scenario.walk_minimap_walked`（轉身並走三步：4 格）。

## 4. `data/stage3d.json` 的 "firstPerson"

| 鍵 | 說明 | 預設 |
|---|---|---|
| `wallHeight` | 此視角的牆高（公尺） | 2.0 |
| `cameras` | 鏡頭的位置，各有 `name`（各語言）、`eyeHeight`（高幾公尺）、`back`（在英雄那格中心後方幾公尺）、`pitch`（往下看幾度）、`fov`（上下幾度） | 近 1.15 / 0.35 / 10° / 62°，遠 2.65 / 1.35 / 47° / 62°，高 2.6 / 1.6 / 32° / 60° |
| `camera` | 開始時用哪一個（0 近、1 遠、2 高） | 1（遠） |
| `follow` | 鏡頭跟上移動的速度（1/秒） | 12 |
| `turn` | 轉向的速度（1/秒） | 12 |
| `heights` | 各種類一格精靈的高度，取代 `sprites` 的 `heights` | monster 1.4、npc 1.6、item 0.6、door 1.9、event 1.0、other 1.2 |
| `pad` `size` | 箭頭按鈕的大小（設計像素） | 64 |
| `pad` `phoneSize` | 手機上的大小（2026-12-05；[12](12_UI_LAYOUT.md) §4.1） | 120 |

**鏡頭**（擁有者 2026-11-30：最初的鏡頭高 1.15 公尺、後 0.35 公尺「太近，讓玩家感覺很不好」；「鏡頭高一點、後一點……可以調整」）：

- **遠**是預設：高 2.65 公尺、在他後方 1.35 公尺、往下看 47 度（擁有者，2026-12-05）。**近**是最初那個，在他眼睛的位置。**高**在牆頂之上（2.6 公尺），
  像跟著他的鏡頭一樣越過牆往下看。
- **他背後有牆：** 顯示主角且開啟透視牆（預設）時，鏡頭保持在他身後原本的位置，擋在鏡頭與他之間的牆畫成半透明（見上方透視）：
  F01 的第一格背後緊貼著牆，開場時他也不會被遮住（擁有者，2026-12-05：「when game start character is not shown」）。兩者有一項
  關閉時，鏡頭在牆頂以下，若他背後有牆，鏡頭會靠近（緊貼背後的牆 0.4 公尺，兩格外的牆 1.4 公尺），並緩緩移過去。
- **除錯：遊戲 > First-person camera**（F1 也有相同的控制）：**Near / Far / High** 選用 `cameras` 中的一個（使用中的有 *），
  滑桿可設定其間任何數值：**Height**（高）0.2–8 公尺、**Back**（後）0–6 公尺、**Looks down**（往下看）−30–89 度、
  **Field of view**（視角）30–110 度（Ctrl + 點滑桿可輸入數字）。背後的牆讓鏡頭靠近時，視窗會顯示目前實際的後退距離。
  **Camera back to stage3d.json** 取消滑桿的調整。會保存在 `settings.json`（§2）；要讓所有人都從它開始，請寫進 `cameras`。

## 5. 程式碼

- `game_walk3d.cpp`：`f_Walk3DCamera`（第一人稱鏡頭）、`f_Walk3DWallHeight`、`f_MoveByArrow`、`f_FpTurn`，
  `f_SetFirstPerson`。
- `systems/ui/fp_pad.h`（`toms::cFpPad`，獨立的物件；docs/project/12 §8）：畫面上的箭頭（`f_Buttons`、`f_Press`、
  `f_HeldDir`、`f_LightAction`、`f_Draw`）；它透過事件告訴遊戲走一步或轉向。
- `game_input.cpp`：按鍵、按住重複（`game.cpp`）與點擊移動都經過 `f_MoveByArrow`。畫面上的按壓先交給箭頭
  （`f_HandleTouch`）。
- `systems/ui/gameplay_debug.h`（`toms::cGameplayDebug`，獨立的物件；docs/project/12 §8）：鏡頭（`f_LoadCamera`、`f_CameraOfPlace`）、迷霧設定、Save 與 Set all to default、視窗。`game_walk3d.cpp`：`f_Walk3DCamera` 中的背後牆壁處理。
- `game_scene_draw.cpp`：F1 > View。`game_scenario.cpp`：`"viewMode"`，以及預期 `"facing"`（0 北 .. 3 西）與 `"at"`
  （[x, y]，英雄的格子）。第一人稱時，`"walk3d"` 檢查點擊他前方的一格。

## 6. 測試

`scenario.menu_debug_gameplay`：系統清單的游標在「除錯：遊戲」；按 Enter 開啟它的視窗並關閉選單（顯示樓層）。

`scenario.walk_first_person`：F01 的第一人稱。按 E 讓他面向東，往前兩步，再按 ← 側移一格（往北）而不轉向。樓層以 3D 繪製，
點擊前方的格子能找到它，他面向東（1），站在 (4, 13)：起點 (2, 14) 東邊兩格、北邊一格。
`scenario.walk_saved_debug`：已存的 `"gameplayDebug"`（第一人稱、調高的高鏡頭、關閉迷霧）會被讀回。
`unit.title_screen_test`：`"gameplayDebug"` 在 settings.json 中保存，且沒有改變時不會寫入。

## 7. 之後（尚未要求）

- 走廊上方的天花板（目前牆上方的黑暗是迷霧的顏色）。
- 俯視時也顯示箭頭（給手機用）。（按住畫面箭頭會重複：2026-12-05 已完成，§1。）
- 第一人稱成為玩家的設定並存檔（目前是測試開關）。
