# 自動輸入法

<img src="Source/Images/Images.xcassets/AppIcon.appiconset/128X128.png" width="96" alt="自動輸入法的圖示">

自動輸入法是 macOS 上的注音輸入法。注音和英文可以混著打，不用按 Shift 或切換輸入法，
由輸入法自己判斷你打的是中文還是英文。

打 `ji3y94use` 空白 `line` 空白，出來的就是「我在use line 」。

它以開放原始碼的[小麥注音輸入法](https://github.com/openvanilla/McBopomofo)為基礎，
選字、詞庫和設定都沿用小麥注音，再加上中英混打。混打的做法參考了 Windows 上的華碩智慧輸入法。

> **目前還在開發中。** 2026-12-01 第一次在真的 Mac 上試用，結果大致正常，但只在一台 Mac 上試過。
> 安裝程式沒有 Apple 的簽章，安裝時要多一個解除封鎖的步驟。

## 目錄

- [它能做什麼](#它能做什麼)
- [系統需求](#系統需求)
- [下載和安裝](#下載和安裝)
- [怎麼用](#怎麼用)
- [輸入法怎麼判斷中文和英文](#輸入法怎麼判斷中文和英文)
- [已知限制](#已知限制)
- [更新和移除](#更新和移除)
- [回報問題](#回報問題)
- [和小麥注音、華碩智慧輸入法的關係](#和小麥注音華碩智慧輸入法的關係)
- [給開發者](#給開發者)
- [授權和致謝](#授權和致謝)

## 它能做什麼

| 按鍵（大千鍵盤） | 出來的字 | 說明 |
|---|---|---|
| `su3cl3` | 你好 | 和一般注音一樣 |
| `hello` 空白 | hello | 英文字打完按空白 |
| `ji3y94use` 空白 `line` 空白 | 我在use line | 中文後面直接打英文 |
| `hellosu3` | hello你 | 英文後面直接打中文，不用先按空白 |
| `Hello` 空白 | Hello | 有大寫字母的一律當英文 |
| `top10` 空白 | top10 | 英文加數字保持完整 |

表格裡的中文字是舉例，實際出來的字由選字決定，和小麥注音相同。

除了混打，其他功能都是小麥注音原本的：自動選字、使用者詞庫、選字窗、標點符號、各種偏好設定。

## 系統需求

- macOS 13 以上。
- Intel 和 Apple 晶片的 Mac 都可以。
- 混打只支援大千（標準）、倚天、IBM 三種注音鍵盤排列。其他排列可以用，但只有一般注音的功能。

## 下載和安裝

完整的步驟和遇到問題時的處理方式在 [TRYING.md](TRYING.md)，這裡是摘要。

**下載**

1. 登入 GitHub（下載需要登入，任何帳號都可以）。
2. 打開[建置紀錄](https://github.com/zihjing/mac-zhuyin-mixed-ime/actions/workflows/mixed-input-build.yml)，點最上面一筆有綠色勾勾的紀錄。
3. 在頁面最下面的 Artifacts 點 **AutoIMEInstaller** 下載。
4. 下載到的壓縮檔要解兩次，最後得到安裝程式 `AutoIMEInstaller`。

**安裝**

1. 打開「終端機」，輸入下面這行（最後有一個空格），先不要按 Enter：

   ```
   xattr -dr com.apple.quarantine
   ```

2. 把 `AutoIMEInstaller` 拖進終端機視窗，再按 Enter。這一步是解除 macOS 對未簽章程式的封鎖。
3. 點兩下 `AutoIMEInstaller`，按「同意安裝」。
4. 點螢幕右上角的輸入法選單，選「自動輸入法」。
   選單裡沒有的話，到「系統設定 > 鍵盤 > 輸入方式 > 編輯」，按 +，在「繁體中文」裡加入。

輸入法選單裡的圖示是深灰色方塊，左邊「ㄅ」、右邊白底的「A」。

## 怎麼用

選了「自動輸入法」之後直接打字，不用切換中英文。

- **中文**和平常的注音一樣：打注音、按聲調，字會出現在有底線的組字區，按 Enter 送出。
  送出前按空白或向下鍵可以選字。
- **選字窗**打開之後，按空白換到下一個候選字，到最後一個再按會回到第一個；按 Enter 確定。
  要一次換一頁，按 Shift + 空白或 Page Down。這一點和小麥注音不同，小麥注音的空白是換頁。
- **英文**直接打，打完按空白。
  - 前面沒有還沒送出的中文時，英文按了空白就直接送出。
  - 前面有還沒送出的中文時，英文會留在組字區，和中文一起等 Enter。這樣前面的中文還能回頭選字。
- **還沒判定的按鍵**會先顯示在組字區：還可能是注音時顯示注音符號，確定不是注音後顯示英文字母。
- **Enter**：把還沒判定的按鍵原樣送出，不做判斷。
- **Esc**：清掉還沒判定的按鍵。
- **Backspace**：一次刪一個按鍵或一個字。

**關掉混打**：點輸入法選單裡的「中英混打」，再點一次就打開。關掉之後就是一般的注音輸入法。

**兩個模式**：輸入法選單裡有「自動輸入法」和「自動輸入法（傳統注音）」。
混打只在前者有作用。後者是逐字選字的傳統注音，圖示是單獨一個「ㄅ」。

## 輸入法怎麼判斷中文和英文

輸入法會先把按鍵收集起來，等你按下**聲調鍵**（大千鍵盤的 `3` `4` `6` `7`）或**空白鍵**時才判斷：

1. **整段按鍵是一個合法的注音，就是中文。**
   注音必須照「聲母、介音、韻母、聲調」的順序打。
2. **英文後面直接接一個注音，就切成兩段。**
   例如 `hellosu3` 是 `hello` 加「ㄋㄧˇ」。
   - 用聲調數字鍵結尾時，前面的英文是什麼都可以切：`abc2k7` 是 `abc` 加「ㄉㄜ˙」。
   - 用空白鍵（一聲）結尾時，前面必須是詞表裡的常見英文詞：`appu` 空白是 `app` 加「ㄧ」。
3. **其他都是英文。**

幾個特別的情況：

| 情況 | 例子 | 結果 |
|---|---|---|
| 整段是詞表裡的英文詞，就不拆開 | `setup` | `setup`，不是 `set` 加「ㄧㄣ」 |
| 單獨一個聲母不算中文 | `a` 空白 | `a`，不是「ㄇ」 |
| 同時是注音也是英文的按鍵，跟著前一個詞走 | `use` 空白 `up` 空白 | `use up` |
| 同上，前面是中文或沒有前文 | `su3up` 空白 | 「你」加「ㄧㄣ」的字 |
| 含大寫字母 | `Wall` | 一律是英文 |

英文詞表有七萬多個詞，來自 [SCOWL](http://wordlist.aspell.net/)，另外補了一些品牌和科技用語。

完整的規則、每條規則的原因和誤判率的統計，在 [Source/Engine/MixedInput/README.md](Source/Engine/MixedInput/README.md)。

## 已知限制

- **數字鍵本身是注音鍵。** 單獨打 `104` 會變成注音。這和一般注音輸入法相同，數字請用數字鍵盤，或先關掉混打。
- **英文後面不能直接接「全用數字鍵打的字」。** 例如「大」（`284`）、「把」（`183`）、「愛」（`94`），
  前面要先按空白。這是為了讓 `top10`、`app284` 這種英文加數字不被拆開。
- **詞表裡沒有的英文字偶爾會被拆開。** 如果它的字尾剛好湊得出一聲的注音，例如 `catup` 會變成 `cat` 加「ㄧㄣ」。
  遇到時可以回報，把那個字加進詞表就能解決。
- **詞表裡沒有的英文後面接一聲的字，要先按空白。** 接二、三、四聲和輕聲的字不用。
- **注音要照順序打。** 先打韻母再打聲母不會被接受。
- **混打模式下不能單獨打出一個聲母符號**，例如單打一個「ㄇ」。
- **不會自動檢查更新。** 要更新請重新下載安裝。
- **偏好設定和部分說明文字還是寫「小麥注音」。**

## 更新和移除

**更新**：下載新的安裝程式，照同樣的步驟再裝一次，會直接蓋掉舊版，設定和使用者詞庫會保留。
裝完如果行為或圖示沒有變，登出 Mac 的使用者帳號再登入。

**移除**：

1. 到「系統設定 > 鍵盤 > 輸入方式 > 編輯」，選「自動輸入法」，按 − 移除。
2. 在 Finder 按 Shift + Command + G，輸入 `~/Library/Input Methods`，把 `AutoIME` 丟到垃圾桶。
3. 同樣的方式到 `~/Library/Application Support`，把 `AutoIME` 資料夾丟到垃圾桶（有的話）。
4. 登出再登入。

## 回報問題

請到這個專案的 [Issues](https://github.com/zihjing/mac-zhuyin-mixed-ime/issues) 回報，並附上：

- 按了哪些鍵，出來的是什麼，你原本想打的是什麼。
- 在哪個程式裡發生。
- macOS 的版本，以及用的注音鍵盤排列。

**請不要回報給小麥注音的開發團隊。** 這不是小麥注音的官方版本，混打的問題和他們無關。

## 和小麥注音、華碩智慧輸入法的關係

**小麥注音**：自動輸入法是小麥注音的衍生版本，程式碼絕大部分是小麥注音的，依 MIT 授權使用。
兩者的名稱、識別碼和使用者資料夾（`~/Library/Application Support/AutoIME`）都是分開的，
設計上可以同時安裝，互不影響。

**華碩智慧輸入法**：混打的操作方式是照著它做的，判斷規則是對照它的實際行為調整出來的。
這個專案不是華碩的產品，沒有使用華碩的程式碼。
有幾個地方刻意做得和它不一樣，清單在
[Source/Engine/MixedInput/tools/asus-comparison/README.md](Source/Engine/MixedInput/tools/asus-comparison/README.md)。

## 給開發者

**分支**

| 分支 | 內容 |
|---|---|
| `mixed-input` | 自動輸入法的開發分支，所有改動都在這裡 |
| `master` | 小麥注音上游的原始碼，沒有改動 |
| `ci-logs` | 自動建置留下的紀錄摘要，每次建置都會覆寫 |

**主要的改動在哪裡**

| 位置 | 內容 |
|---|---|
| `Source/Engine/MixedInput/` | 判斷中文還是英文的核心邏輯（C++），不依賴 macOS，有自己的說明文件 |
| `Source/KeyHandler.mm` | 按鍵處理流程，在這裡把按鍵交給混打模組 |
| `McBopomofoTests/KeyHandlerMixedInputTests.swift` | 模擬按鍵、檢查組字區和送出文字的測試 |
| `Source/Images/tools/make_icons.py` | 畫出所有圖示的程式 |
| `.github/workflows/mixed-input-build.yml` | 自動測試和建置安裝程式 |

**自動建置**：每次推送到 `mixed-input`，GitHub Actions 會在 macOS 上跑混打模組的測試、
跑輸入法的全部測試（171 項），再編出安裝程式放到該次執行的 Artifacts。

**在 Mac 上自己編譯**：需要 macOS 26、Xcode 26 和 Python 3.9 以上。
用 Xcode 打開 `McBopomofo.xcodeproj`，選 `McBopomofoInstaller`，建置後執行就會安裝。
專案裡的 target 和 scheme 名稱沿用小麥注音的，編出來的程式叫 `AutoIME.app`。

**在 Windows 上開發混打模組**：`Source/Engine/MixedInput/` 可以單獨用 g++ 和 CMake 建置和測試，
做法寫在 [那個資料夾的說明](Source/Engine/MixedInput/README.md)。

## 授權和致謝

- 本專案採用 MIT 授權，全文見 [LICENSE.txt](LICENSE.txt)。散布時必須保留版權聲明和授權條款。
- [小麥注音輸入法](https://github.com/openvanilla/McBopomofo)，OpenVanilla 專案，MIT 授權。
  小麥注音使用的其他元件見 [ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md)。
- 英文詞表來自 [SCOWL](http://wordlist.aspell.net/)，授權聲明在
  [Source/Engine/MixedInput/data/SCOWL-COPYRIGHT.txt](Source/Engine/MixedInput/data/SCOWL-COPYRIGHT.txt)。
- 圖示上的字用 [Noto Sans TC](https://fonts.google.com/noto/specimen/Noto+Sans+TC) 繪製，SIL Open Font License。
