# Linux 訊號處理、檔案權限與 PATH 示範

[English](README.md) · **繁體中文**

一個小型 C 專案，在單一個終端機程式裡示範三個 Linux 核心機制：**訊號處理（signal handling）**、**檔案權限（file permissions）**、以及 **`PATH` 環境變數**。開發與測試環境為 MacBook Air（M5）上 VMware Fusion 跑的 Ubuntu 26.04 LTS（ARM64 / `aarch64`），以及 Windows 筆電上 VirtualBox 跑的 Ubuntu 22.04 LTS（x86_64）。

這個專案原本是「Linux Practicum（Linux實務）」課程的期末報告，但這裡示範的每個概念——攔截訊號、控制檔案權限、把指令註冊進 `PATH`——在日常的 Linux 系統管理與系統程式設計裡都用得到。

## 目錄

- [為什麼做這個專案？](#為什麼做這個專案)
- [功能](#功能)
- [示範](#示範)
- [環境需求](#環境需求) — Linux、macOS、Windows（透過 WSL）皆可
- [編譯與執行](#編譯與執行)
- [把它安裝成系統指令](#把它安裝成系統指令-path-示範)
- [原理說明](#原理說明)
- [專案結構](#專案結構)
- [課程對照](#課程對照)
- [進階示範：安全資料紀錄程式](#進階示範安全資料紀錄程式)
- [完整中文導讀](#完整中文導讀)
- [授權](#授權)

## 為什麼做這個專案？

Linux 課程通常把指令、權限、行程控制、環境變數當成各自獨立的主題來教。這個專案把其中幾個串在一起，用真正的 Linux 使用者（或部署伺服器的工程師）會用的方式：一支能安全回應 `Ctrl+C` 的程式，附帶正確的權限設定，並且像系統指令一樣自己「裝」進環境裡。

## 功能

- 攔截 `SIGINT`（`Ctrl+C`）與 `SIGTERM`（`kill <pid>`），不會讓程式悄悄死掉、什麼都沒清理
- 附上一支沒有任何訊號處理的基準程式（`plain_demo`），對照出核心的預設行為
- 同時示範數字式（`chmod 755`）與符號式（`chmod u+x`）兩種權限寫法
- 示範如何把程式註冊進 `PATH`，讓它表現得像內建指令（`ls`、`gcc` 等）一樣
- 已驗證同一份程式碼和 Makefile 在 ARM64（`aarch64`）與 x86_64 上都能直接編譯與執行
- **進階**：[`data_logger`](#進階示範安全資料紀錄程式)——一支持續寫入資料的程式，支援安全的 Ctrl+C 關閉、第二次 Ctrl+C 強制退出、以及透過 `SIGUSR1` 查詢即時進度，並對照一個沒有訊號處理、會真正遺失資料的版本
- **進階+**：[`data_logger_plus`](#再進一步data_logger_plus)——加上 `kill`（`SIGTERM`）也能安全關閉、不停機存檔（`SIGUSR2`）、以及先存檔再暫停／繼續（`Ctrl+Z` → `fg`）

## 示範

```text
$ ./signal_demo
PID: 4821
Running. Press Ctrl+C, or from another terminal run 'kill -SIGINT 4821' or 'kill -SIGTERM 4821'...
Running...
Running...
^C
Caught SIGINT (Ctrl+C)
Running safe shutdown...
```

從另一個終端機也能直接對它送訊號：

```text
$ kill -SIGTERM 4821
```
```text
Caught SIGTERM (kill)
Running safe shutdown...
```

`SIGKILL`（`kill -SIGKILL <pid>` 或 `kill -9 <pid>`）是唯一的例外——它會立即終止程式，而且**任何程式都無法攔截、阻擋或忽略它**。

對照一下完全沒有處理函式的基準程式：

```text
$ ./plain_demo
Running. Try Ctrl+C...
Running...
^C
$
```

沒有訊息、沒有清理——程式直接消失。這個差異就是這個專案的重點所在。

## 環境需求

這個專案用的是 **POSIX API**（`signal.h`、`unistd.h`、`chmod` 權限系統），所以任何類 Unix 系統上都能原生執行：

| 系統 | 支援度 | 說明 |
|---|---|---|
| **Linux** | ✅ 原生支援 | 已在 Ubuntu 26.04 LTS（ARM64）與 Ubuntu 22.04 LTS（x86_64）測試過。安裝 GCC：`sudo apt install build-essential` |
| **macOS** | ✅ 原生支援 | macOS 底層也是 POSIX 系統，**不需要任何虛擬機**。安裝 Xcode Command Line Tools：`xcode-select --install`，裝好之後直接在「終端機」App 裡用 `gcc` / `clang`，下面所有指令都通用 |
| **Windows** | ⚠️ 需透過 WSL | 原生 Windows（cmd / PowerShell）沒有 `chmod` 權限系統、沒有 `SIGTERM` 這種 POSIX 訊號機制，`PATH` 的運作方式也不一樣。建議安裝 **[WSL](https://learn.microsoft.com/zh-tw/windows/wsl/install)**，在 Windows 裡跑一個真正的 Linux 環境 |

<details>
<summary>在 Windows 上設定 WSL</summary>

```powershell
wsl --install
```

依指示重新開機，從「開始」選單打開安裝好的 **Ubuntu** App，接下來照本文件下面的編譯／執行步驟做，指令完全不用改，在 WSL 裡一樣能跑。
</details>

## 編譯與執行

> 第一次操作、或要給組員跟著做：[`docs/HANDS_ON_TUTORIAL.md`](docs/HANDS_ON_TUTORIAL.md) 把下面每一步都加上中文解說，照著打一遍就能重現整個專案。

```sh
git clone <你的-repo-網址>
cd linux-signal-handling-demo
make
./signal_demo
```

按下 `Ctrl+C` 就能看到處理函式攔截訊號，或從另一個終端機執行：

```sh
kill -SIGINT <pid>
kill -SIGTERM <pid>
```

編譯沒有處理函式的基準程式來對照：

```sh
make plain_demo
./plain_demo
```

## 把它安裝成系統指令（PATH 示範）

```sh
mkdir -p ~/my_cmds
cp signal_demo ~/my_cmds/
echo 'export PATH="$HOME/my_cmds:$PATH"' >> ~/.bashrc
source ~/.bashrc
```

現在 `signal_demo` 可以在任何資料夾下執行，不用加 `./`：

```sh
cd /tmp
signal_demo
```

確認實際上會執行哪一個檔案，並確認它不是 shell 內建指令或別名：

```sh
which signal_demo
type signal_demo
```

## 原理說明

### 1. 訊號處理

每個 Linux 行程都有一張由核心維護的**訊號處置表（signal disposition table）**。`signal(SIGINT, handle_signal)` 把 `SIGINT` 那一項從「執行預設動作」改成「改叫這個函式」。這就是為什麼跟一般程式不同，`signal_demo` 會印出自己的訊息、用 `exit(0)` 自己收尾，而不是直接被核心殺掉。

訊號不只是鍵盤觸發的——任何（有權限的）行程都能用 `kill <訊號> <pid>` 對另一個行程送出訊號。`signal_demo` 特地用 `getpid()` 印出自己的 PID，方便另一個終端機鎖定它。`SIGKILL`（訊號 9）是核心保證「行程一定能被強制終止」的手段，這也是為什麼 `kill -9` 是程式卡死時的最後手段。

### 2. 檔案權限

```text
-rwxr-xr-x
 owner  group  others
```

每個檔案對**擁有者**、**群組**、**其他所有人**分別有獨立的讀/寫/執行權限。同一個改動可以用兩種方式寫：

| 目標 | 符號式 | 數字式 |
|---|---|---|
| 幫擁有者加上執行權 | `chmod u+x file` | `chmod 744 file` |
| 拿掉群組的寫入權 | `chmod g-w file` | `chmod 644 file` |
| 讓所有人唯讀 | `chmod a=r file` | `chmod 444 file` |

數字式是把每組的 `read(4) + write(2) + execute(1)` 加總。拿掉執行位元（`chmod 644 signal_demo`）會讓程式被 `Permission denied` 擋下；加回去（`chmod 755 signal_demo`）就能再跑。

權限（`rwx`）跟**擁有權**是分開的系統——`ls -l` 在權限字串後面印出的那兩欄（例如 `user314 user314`）才是擁有權。`chown` 改擁有者，`chgrp` 改擁有群組。

### 3. `PATH` 環境變數

`PATH` 其實就是一串用冒號分開的資料夾清單，例如：

```text
/home/user/my_cmds:/usr/local/bin:/usr/bin:/bin:/usr/games
```

當你打一個不含斜線的指令名稱，shell 會「由左到右」依序檢查每個資料夾，執行第一個找到的可執行檔——這也是為什麼順序很重要：加在 PATH **最前面**的資料夾比系統資料夾更早被檢查；加在**最後面**則最後才被檢查。`.bashrc` 在每次開啟新 shell 時都會被讀取，這就是為什麼 `export PATH=...` 要寫在那裡，而 `source ~/.bashrc` 可以立刻讓它生效、不用重開機。

### 4. 架構驗證

```sh
uname -m        # aarch64
file signal_demo  # ELF 64-bit ... ARM aarch64
```

C 語言「原始碼」完全跨平台——同一份 `signal.h` 程式碼在 x86 或 ARM 上都能原封不動編譯——但**編譯完成的執行檔是跟特定架構綁死的**。在這台 ARM64 機器上編譯出來的執行檔，沒辦法直接搬到 x86 機器上執行。

## 專案結構

```text
.
├── src/
│   ├── signal_demo.c           # 攔截 SIGINT + SIGTERM，印出自己的 PID
│   ├── plain_demo.c            # 沒有任何訊號處理的基準程式，用來對照
│   ├── data_logger.c           # 進階示範：安全關閉、強制退出、即時進度查詢
│   ├── data_logger_unsafe.c    # 同樣的工作內容，但沒有訊號處理 —— 真的會遺失資料
│   └── data_logger_plus.c      # data_logger 再加上：kill 安全關閉、不停機存檔、先存檔再暫停／繼續
├── docs/
│   ├── Linux_Practicum_Final_Report.pptx   # 完整簡報，含英文講稿
│   ├── Chinese_Study_Guide.md               # 逐頁中文解說（個人複習用）
│   └── HANDS_ON_TUTORIAL.md                 # 組員實作教學，一步一步跟著做
├── Makefile
├── LICENSE
├── README.md         # 英文版
└── README.zh-TW.md   # 這份文件（繁體中文版）
```

## 課程對照

| 課程單元 | 專案對應實作 | 重要性 |
|---|---|---|
| 行程與訊號 | 用 `sigaction` 處理 6 個訊號，handler 只設 flag | 程式停下來之前資料已經存好 |
| 檔案權限與擁有權 | `chmod 644/755/u+x`、`chown`、`chgrp` | 多人共用系統的存取控制基礎 |
| 環境變數 `PATH` | 在 `~/.bashrc` 裡 `export PATH`，搭配 `which` / `type` | 讓任何工具都能像系統指令一樣全域使用 |
| 軟體安裝 | `apt install build-essential` | 建立整個專案依賴的 GCC 工具鏈 |

## 進階示範：安全資料紀錄程式

前面的 `signal_demo` 證明了一個行程「可以」攔截訊號。`data_logger` 更進一步：它是一支真的在做事的程式——每秒把一筆帶時間戳記的紀錄寫進檔案——並用訊號回答三個實際的問題：

1. **安全中斷它會怎樣？**（按一次 `Ctrl+C`）
2. **不想等了、現在就要它死掉怎麼辦？**（連按兩次 `Ctrl+C`）
3. **可以在不中斷它的情況下查看進度嗎？**（`kill -SIGUSR1 <pid>`）

而 `data_logger_unsafe` 做的是**一模一樣的工作**，但完全沒有訊號處理，拿來對照「安全」到底帶來了什麼差別。

`make` 已經把這兩支程式都編譯好了（見[編譯與執行](#編譯與執行)）。

### 1. 沒有處理訊號的版本會遺失資料

```sh
./data_logger_unsafe
```

讓它印幾行「Working... record N」，然後按 `Ctrl+C`。預設的 `SIGINT` 動作會立刻終止程式——包括檔案寫入緩衝區裡還沒寫進磁碟的那些紀錄，因為程式從來沒有呼叫 `fflush()` 或 `fclose()`：

```sh
cat progress_unsafe.log
```

儘管終端機印出了好幾行「Working...」，這個檔案常常是**空的**，或是漏掉最後幾筆紀錄。資料並不是從終端機消失的——`stdout` 接到真正的終端機時是「行緩衝」，會立刻印出來——但寫進「檔案」的那份輸出是「全緩衝」，根本沒機會寫進磁碟。

### 2. 按一次 Ctrl+C 會完整存檔

```sh
./data_logger
```

按一次 `Ctrl+C`。`data_logger` 會攔截 `SIGINT`、停止迴圈，花幾秒鐘明確地存檔：

```text
[Signal] SIGINT caught. Saving progress and shutting down safely... (press Ctrl+C again to force quit immediately)
[Shutdown] Saving final data, please wait... (press Ctrl+C again to abort immediately)
[Safe Shutdown] Flushed and saved 7 records to progress_safe.log. Goodbye.
```

```sh
cat progress_safe.log
```

終端機印出的每一筆紀錄，檔案裡都有，一筆不少。

### 3. 第二次 Ctrl+C 會強制立即退出

上面「正在存檔」那一步是刻意設計成不會瞬間完成的——真實世界的收尾工作（存一大塊緩衝區、關閉網路連線、完成一筆資料庫交易）通常也不會是瞬間的。如果你不想等，**在那個等待的時間窗口裡**再按一次 `Ctrl+C`：

```text
[Signal] Second SIGINT caught. Forcing immediate exit — any unsaved data will be lost!
```

程式會透過 `_exit()` 立刻結束，直接跳過原本準備執行的 `fflush()` / `fclose()`。`progress_safe.log` 最後會是空的——證明就算是「安全版」的程式，也只有在讓它把關閉流程跑完的情況下才是安全的。

### 4. 不中斷程式、直接查詢進度

從第二個終端機，用程式啟動時印出的 PID：

```sh
kill -SIGUSR1 <pid>
```

正在執行的 `data_logger` 會印出目前的紀錄筆數，然後繼續跑——不會中斷、也不會結束：

```text
[Progress] 12 records processed so far (pending flush).
```

### 為什麼要這樣設計

- **處理函式只負責設定旗標。** `handle_sigint` 和 `handle_sigusr1` 都只是設定 `volatile sig_atomic_t` 變數；真正做事的是主迴圈（檢查旗標、印進度、存檔）。這樣做的原因是：大多數 C 標準函式庫的函式——包括 `printf` / `fprintf`——都**不保證**在訊號處理函式裡呼叫是安全的（not async-signal-safe）。
- **唯一的例外是強制退出**，因為它必須真的「立刻」發生，不能等主迴圈下一輪才注意到旗標。它的處理函式直接呼叫 `write()` 和 `_exit()`——這兩個函式才真的是 async-signal-safe 的——而不是 `printf()` / `exit()`。
- **用「計數」而不是「切換」**來分辨第一次跟第二次 `Ctrl+C`：一個 `static volatile sig_atomic_t sigint_count` 每收到一次 `SIGINT` 就加一，處理函式再依據這是第 1 次還是之後的次數來決定分支。

### 再進一步：`data_logger_plus`

`data_logger` 在按 `Ctrl+C` 時會保護資料，但 `kill <pid>` 送出的是 `SIGTERM`，它沒有處理，於是預設動作直接把程式結束，還沒寫進磁碟的紀錄全部遺失：

```text
$ ./data_logger &        # 讓它寫幾筆紀錄
$ kill <pid>
Terminated
$ wc -l < progress_safe.log
0
```

`data_logger_plus` 保留 `data_logger` 原本的全部功能，再加三件事，讓同一支程式證明訊號不只是用來停止程式，還能**保護資料、控制行程、查詢工作進度**：

| 訊號 | 怎麼送 | `data_logger_plus` 會做什麼 |
|---|---|---|
| `SIGINT` | `Ctrl+C` | 全部存檔後安全結束 |
| `SIGINT`（第二次） | 再按一次 `Ctrl+C` | 立刻強制結束（沒存的資料會遺失） |
| `SIGTERM` | `kill <pid>` | **新增：**跟 `Ctrl+C` 一樣安全關閉 |
| `SIGUSR1` | `kill -USR1 <pid>` | 印出已寫入、已存檔、還在記憶體裡的筆數，繼續跑 |
| `SIGUSR2` | `kill -USR2 <pid>` | **新增：**立刻存檔，程式繼續跑 |
| `SIGTSTP` / `SIGCONT` | `Ctrl+Z`，再輸入 `fg` | **新增：**先存檔再暫停，之後繼續 |
| `SIGKILL` | `kill -9 <pid>` | 無法攔截，資料會遺失（這是刻意的對照） |

在一個終端機執行，從第二個終端機送訊號：

```sh
./data_logger_plus            # 終端機 A：記下它印出的 PID
kill -USR1 <pid>              # 終端機 B：查進度，例如 8 筆已寫入、0 筆已存檔
kill -USR2 <pid>              # 存檔點：紀錄已經寫進磁碟
wc -l < progress_plus.log     # 程式還在跑，檔案行數已經增加
kill <pid>                    # 安全關閉：每一筆都存好了
```

暫停與繼續：在終端機 A 按 `Ctrl+Z`。程式會先存檔，再用 `raise(SIGSTOP)` 讓自己真的停下來；`ps -o stat= -p <pid>` 會顯示 `T`，檔案也不再增加。輸入 `fg` 後它會印出 `[Resume]`，從下一筆接著寫。

為什麼要攔截 `SIGTSTP`，而不是用預設動作：預設動作會在資料還留在記憶體時就把程式停住。攔截之後，程式可以先存檔，再用無法攔截的 `SIGSTOP` 真正停下來。

## 完整中文導讀

想要逐張投影片、更完整的中文解說（含每一頁的「一句話重點」跟關鍵英文詞彙對照表），請看：[`docs/Chinese_Study_Guide.md`](docs/Chinese_Study_Guide.md)。

## 授權

[MIT](LICENSE)
