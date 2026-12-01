# 中英混打判斷模組（MixedInput）

這個資料夾是「注音和英文不用切換就能混著打」的核心邏輯。它只負責一件事：
看使用者按了哪些鍵，判斷那是注音還是英文。

它不碰選字、不碰畫面，也不依賴 macOS，所以可以在 Windows 上開發和測試。
小麥注音的按鍵處理流程（`Source/KeyHandler.mm`）會呼叫它，再依照判斷結果組字或輸出英文。

目前狀態：判斷邏輯已完成，也已經接進輸入法本體。
2026-11-30 在 GitHub Actions 的 macOS 上編譯通過，171 項測試全過，其中 30 項是混打的模擬按鍵測試。
**還沒有在真的 Mac 上用手打過字。**

## 接進輸入法之後的行為

- 混打只在「小麥注音」模式、大千／倚天／IBM 鍵盤配置下啟用，可以從輸入法選單的「中英混打」開關。
- 還沒判定的按鍵顯示在組字區：還可能是注音時顯示注音符號，確定不是注音後顯示原本的英文字母。
- 判定為英文時，如果組字區是空的，英文直接送出，就像用英文鍵盤打字。
  如果組字區裡有中文，英文會留在組字區，和中文一起等 Enter 送出，這樣前面的中文還能選字。
- 組字區裡的英文一個字母佔一格，游標和 Backspace 都是一次一個字母。
- 還沒判定時按 Enter，按鍵原樣送出。按 Esc 清掉還沒判定的按鍵。
- 還沒判定時切換視窗或用滑鼠點別處，按鍵原樣送出，不會遺失。

## 判斷規則

模組會把按鍵先收集起來，等到按下聲調鍵（大千配置的 `3` `4` `6` `7`）或空白鍵（一聲）時才判斷。
依序檢查：

1. **整段是合法的注音音節，就是中文。**
   音節必須照「聲母、介音、韻母、聲調」的順序輸入，而且字典裡要有這個音。
   順序的限制很重要：`wall` 的四個鍵如果不管順序，會被合併成「ㄇㄠ」。
2. **英文後面直接接音節，就切成兩段。**
   例如 `hellosu3` 是 `hello` 加「ㄋㄧˇ」。切的條件看最後按的是什麼：
   - **按聲調數字鍵**：前面的英文是什麼都可以切，例如 `abc2k7` 是 `abc` 加「ㄉㄜ˙」。
     聲調鍵是很強的注音訊號。
   - **按空白鍵（一聲）**：前面的英文必須是詞表裡的常見詞，例如 `appu` 是 `app` 加「ㄧ」。
     每個英文字後面都會按空白，所以要保守。
   - 兩種切法都有的時候，優先選前面留下已知英文詞的那一種。
3. **其他都是英文。** 按空白時送出。

按 Enter 是把還沒判定的按鍵原樣送出，不做判斷。

另外有幾條保護規則，都是從實際資料分析和華碩輸入法的對照測試得出來的：

| 規則 | 例子 | 原因 |
|---|---|---|
| 整段是詞表裡的英文詞就不切 | `setup` 不是 `set` 加「ㄧㄣ」 | 字尾湊得出音節的英文詞很多 |
| 單獨的聲母不算中文 | `a` 不是「ㄇ」 | 冠詞 a、複數字尾 s 都會中招 |
| 按空白時，前面的英文詞要夠常見、至少兩個字母 | `gpd9` 不是 `gp` 加「ㄎㄞ」 | 冷僻縮寫太容易湊成詞 |
| 英文後面全是數字鍵的音節不切 | `top10` 不是 `top` 加「ㄅㄢ」，`app284` 不是 `app` 加「ㄉㄚˋ」 | 英文加數字很常見 |
| 英文詞加數字保持完整 | `part3` 不是 `par` 加「ㄔˇ」 | 同上 |

**同時是注音也是英文的按鍵**（例如 `up` 也是「ㄧㄣ」）跟著前一個詞的語言走。
前面是英文就當英文，前面是中文或沒有前文就當中文。
詞表裡等級標成 1 的詞（目前有 `no` 和 `x86`）永遠當英文。
含大寫字母的一律是英文。

這些規則和華碩智慧輸入法的差別，記錄在 `tools/asus-comparison/README.md`。

## 檔案

| 檔案 | 用途 |
|---|---|
| `MixedInputBuffer.h/.cpp` | 判斷邏輯本體 |
| `EnglishLexicon.h/.cpp` | 英文詞表的讀取和查詢 |
| `EnglishTextLanguageModel.h` | 讓英文字母可以和中文一起放進組字區 |
| `MixedInputBufferTest.cpp`、`EnglishLexiconTest.cpp`、`EnglishTextLanguageModelTest.cpp` | 自動測試 |
| `MixedInputTestSupport.h` | 測試和工具共用的輔助函式 |
| `MixedInputTool.cpp` | 命令列工具，用來試打和分析 |
| `data/test-cases.txt` | 用真實詞表驗證的案例，可以直接加行 |
| `data/english-words.txt` | 英文詞表（自動產生，不要手改） |
| `data/english-extra.txt` | 手動補充的英文詞（品牌、科技用語） |
| `data/valid-readings.txt` | 合法音節表（自動產生，只給測試用） |
| `data/SCOWL-COPYRIGHT.txt` | 英文詞表來源 SCOWL 的授權聲明 |
| `tools/` | 產生資料檔的腳本，以及 Windows 的建置腳本 |

英文詞表來自 [SCOWL](http://wordlist.aspell.net/) 2020.12.07，取到 size 50 為止。
SCOWL 的授權允許自由使用和散布，條件是保留它的著作權聲明。
每個詞有一個等級，數字越小越常見。

## 在 Windows 上建置和測試

需要一個裝了 g++、cmake、ninja 的 conda 環境：

```powershell
conda create -n ime-build --override-channels -c conda-forge git gxx cmake ninja
```

然後在這個資料夾執行：

```powershell
powershell -ExecutionPolicy Bypass -File tools\build-and-test.ps1
```

小麥注音其他的引擎程式碼用到 POSIX 的 mmap，在 Windows 上編不過。
所以這個資料夾的 `CMakeLists.txt` 可以單獨建置。
在 macOS 上它會跟著 `Source/CMakeLists.txt` 一起建置和測試。

## 新增測試案例或英文詞

**加測試案例**：在 `data/test-cases.txt` 加一行，格式是 `按鍵 => 預期結果`，寫法在檔案開頭有說明。
加完重跑測試即可，不用重新編譯。

**加英文詞**：在 `data/english-extra.txt` 加一行，然後重新產生詞表：

```powershell
python tools\build_english_lexicon.py <SCOWL 的 final 資料夾> data\english-extra.txt data\english-words.txt
```

## 試打和分析

```powershell
# 試打幾組按鍵，結果寫到 out.txt（UTF-8）。底線代表空白鍵。
build\MixedInputTool.exe type data out.txt "su3cl3hello_" "gpt4_"

# 列出詞表裡會被當成中文的英文詞
build\MixedInputTool.exe collisions data collisions.tsv

# 拿一份詞表外的單字清單，看有多少會被誤判
build\MixedInputTool.exe probe data probe.tsv words.txt
```

目前的分析結果：

- 詞表裡 73,705 個英文詞，有 41 個單獨輸入時會變成中文。大多是單一字母和兩個字母的縮寫。
- 詞表外的 57,314 個罕見英文字（SCOWL size 55 到 70），有 939 個會被誤切，約 1.6%。
  主要是字尾 `y`（「ㄗ」）、`al`（「ㄇㄠ」）、`t`（「ㄔ」）和 `ful`（「ㄑㄧㄠ」）。
  如果不允許單鍵的一聲字從英文後面切出來，會降到 356 個，
  代價是「app一直」這種寫法要先按空白。這個取捨是使用者選的。

## 已知限制

- **數字鍵本身是注音鍵。** `104` 會變成「ㄅㄢˋ」。這和一般注音輸入法相同，數字要用數字鍵盤或切到英文。
- **詞表外的英文字，如果是「詞表裡的詞」加上湊得出一聲音節的字尾，會被誤切。**
  例如 `catup` 會變成 `cat` 加「ㄧㄣ」。把這個字加進 `english-extra.txt` 就能解決。
- **詞表外的英文後面接一聲的字，要先按空白。** 例如 `zzzzd9` 不會切。接其他聲調的字不用。
- **英文後面不能直接接全用數字鍵打的字。** 例如「大」（`284`）、「把」（`183`）、「愛」（`94`），前面要先按空白。
- **不接受不照順序打的注音。** 例如 `us3`。
- **只支援每個鍵對應一個注音符號的鍵盤配置。** 大千、倚天、IBM 可以，許氏、倚天 26 鍵、漢語拼音不行。
- **混打模式下不能單獨打出聲母符號**（例如單打一個「ㄇ」）。

## 在 macOS 上的編譯和測試

這個專案在 Windows 上開發，macOS 的部分由 GitHub Actions 編譯和測試，
設定在 `.github/workflows/mixed-input-build.yml`。每次推送到 `mixed-input` 分支時它會：

1. 在 macOS 上重跑這個資料夾的測試。
2. 編譯輸入法並執行全部測試，包含 `McBopomofoTests/KeyHandlerMixedInputTests.swift`，
   那是模擬按鍵、檢查組字區和送出文字的測試。
3. 編出安裝程式，放在該次執行頁面的 Artifacts，可以下載到 Mac 上安裝。
4. 把編譯錯誤和測試結果的摘要推到 `ci-logs` 分支，不用登入 GitHub 也讀得到。

## 還沒做的事

1. 還沒判定的按鍵在畫面上怎麼顯示。目前是注音和英文字母二選一。
   華碩的做法是文字區一律顯示英文字母，旁邊用提示框顯示注音，試用後再決定要不要改。
2. 一個「把剛才的判斷翻過來」的快速鍵，給撞鍵時用。
3. 使用者自己的英文詞清單。
4. 輸入法要寫紀錄檔，方便在沒有 Xcode 的 Mac 上測試後回報問題。

第一次在真的 Mac 上試用是 2026-12-01，結果大致成功。

## 圖示

選單列和 App 的圖示都由 `Source/Images/tools/make_icons.py` 畫出來，不要手改圖檔。
要改顏色或字，改那支程式再重跑，用法寫在檔案開頭。
