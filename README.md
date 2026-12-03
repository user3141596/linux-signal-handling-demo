# Linux Signal Handling, Permissions & PATH Demo

A small C project that demonstrates three core Linux mechanisms in one terminal program: **signal handling**, **file permissions**, and the **`PATH` environment variable**. Built and tested on Ubuntu 26.04 LTS (ARM64 / `aarch64`) running in a VM on a MacBook Air (M5).

This started as the final project for a Linux Practicum (Linux實務) course, but every concept here — catching signals, controlling file permissions, and registering a command in `PATH` — applies to everyday Linux system administration and systems programming.

## Table of Contents

- [Why this project?](#why-this-project)
- [Features](#features)
- [Demo](#demo)
- [Requirements](#requirements)
- [Build & Run](#build--run)
- [Install it as a system command](#install-it-as-a-system-command-path-demo)
- [How It Works](#how-it-works)
- [Project Structure](#project-structure)
- [Course Context](#course-context)
- [中文版說明 (Chinese Version)](#中文版說明-chinese-version)
- [License](#license)

## Why this project?

Linux courses usually teach commands, permissions, process control, and environment variables as separate topics. This project ties several of them together the way a real Linux user (or a backend engineer deploying a server) actually would: one program that reacts safely to `Ctrl+C`, ships with the right permissions, and installs itself like a real system command.

## Features

- Catches `SIGINT` (`Ctrl+C`) and `SIGTERM` (`kill <pid>`) instead of letting the process die silently with no cleanup
- A baseline program (`plain_demo`) with no signal handling, to show the default kernel behavior for comparison
- Demonstrates both numeric (`chmod 755`) and symbolic (`chmod u+x`) permission changes
- Shows how to register a program in `PATH` so it behaves like a built-in command (`ls`, `gcc`, etc.)
- Verified to build and run correctly on ARM64 (`aarch64`), not just traditional x86

## Demo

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

From a second terminal, the same program can be signaled directly:

```text
$ kill -SIGTERM 4821
```
```text
Caught SIGTERM (kill)
Running safe shutdown...
```

`SIGKILL` (`kill -SIGKILL <pid>` / `kill -9 <pid>`) is the one exception — it terminates the process instantly and **cannot** be caught, blocked, or ignored by any program.

Compare that to the baseline program with no handler at all:

```text
$ ./plain_demo
Running. Try Ctrl+C...
Running...
^C
$
```

No message, no cleanup — the process just disappears. That difference is the whole point of this project.

## Requirements

- A Linux machine or VM (tested on Ubuntu 26.04 LTS, ARM64)
- GCC (`sudo apt install build-essential` on Debian/Ubuntu)

## Build & Run

```sh
git clone <your-repo-url>
cd linux-signal-handling-demo
make
./signal_demo
```

Press `Ctrl+C` to see the handler catch the signal, or from another terminal run:

```sh
kill -SIGINT <pid>
kill -SIGTERM <pid>
```

Build the no-handler baseline for comparison:

```sh
make plain_demo
./plain_demo
```

## Install it as a system command (PATH demo)

```sh
mkdir -p ~/my_cmds
cp signal_demo ~/my_cmds/
echo 'export PATH="$HOME/my_cmds:$PATH"' >> ~/.bashrc
source ~/.bashrc
```

Now `signal_demo` runs from any directory, with no `./` prefix:

```sh
cd /tmp
signal_demo
```

Check exactly which file will run, and confirm it isn't a shell built-in or alias:

```sh
which signal_demo
type signal_demo
```

## How It Works

### 1. Signal handling

Every Linux process has a **signal disposition table** maintained by the kernel. `signal(SIGINT, handle_signal)` changes the entry for `SIGINT` from "run the default action" to "call this function instead." That's why, unlike a plain program, `signal_demo` prints its own message and calls `exit(0)` on its own terms instead of being killed outright.

Signals aren't only triggered by the keyboard — any process (with permission) can send one to another with `kill <signal> <pid>`. `signal_demo` prints its own PID with `getpid()` specifically so a second terminal can target it. `SIGKILL` (signal 9) is the kernel's guarantee that a process can always be force-terminated, which is why `kill -9` is the classic last resort for a frozen process.

### 2. File permissions

```text
-rwxr-xr-x
 owner  group  others
```

Each file has separate read/write/execute permissions for its **owner**, its **group**, and **everyone else**. The same change can be written two ways:

| Goal                         | Symbolic         | Numeric         |
|------------------------------|------------------|-----------------|
| Add execute for owner        | `chmod u+x file` | `chmod 744 file`|
| Remove write for group       | `chmod g-w file` | `chmod 644 file`|
| Read-only for everyone       | `chmod a=r file` | `chmod 444 file`|

Numeric mode adds `read(4) + write(2) + execute(1)` per group of three. Removing the execute bit (`chmod 644 signal_demo`) blocks the program with `Permission denied`; restoring it (`chmod 755 signal_demo`) lets it run again.

Permissions (`rwx`) are a separate system from **ownership** — the two columns `ls -l` prints right after the permission string (e.g. `user314 user314`). `chown` changes the owning user, `chgrp` changes the owning group.

### 3. The `PATH` environment variable

`PATH` is just a colon-separated list of folders, e.g.:

```text
/home/user/my_cmds:/usr/local/bin:/usr/bin:/bin:/usr/games
```

When you type a command with no slash in it, the shell checks each folder **left to right** and runs the first executable match it finds — which is also why order matters: a folder added to the *front* of `PATH` is checked before system folders; appended to the *end*, it's checked last. `.bashrc` is read every time a new shell starts, which is why `export PATH=...` goes there and `source ~/.bashrc` reloads it immediately without a restart.

### 4. Architecture verification

```sh
uname -m        # aarch64
file signal_demo  # ELF 64-bit ... ARM aarch64
```

C source code is fully portable — the same `signal.h` code compiles unchanged on x86 or ARM — but a **compiled binary is architecture-specific**. A binary built on this ARM64 VM cannot simply be copied onto an x86 machine and run.

## Project Structure

```text
.
├── src/
│   ├── signal_demo.c    # main program: catches SIGINT + SIGTERM, prints its own PID
│   └── plain_demo.c     # baseline program with NO signal handling, for comparison
├── docs/
│   ├── Linux_Practicum_Final_Report.pptx   # full slide deck with speaker notes
│   └── Chinese_Study_Guide.md               # slide-by-slide Chinese explanation (personal study aid)
├── Makefile
├── LICENSE
└── README.md
```

## Course Context

| Course Topic                      | Project Implementation                         | Why It Matters                                            |
|------------------------------------|--------------------------------------------------|-------------------------------------------------------------|
| Process and Signals                | `signal(SIGINT, handler)` catches `Ctrl+C`        | Graceful shutdown instead of an abrupt crash                |
| File Permissions & Ownership       | `chmod 644/755/u+x`, `chown`, `chgrp`             | Access control fundamentals for multi-user systems           |
| Environment Variable `PATH`        | `export PATH` in `~/.bashrc`, `which` / `type`    | Makes any tool globally accessible, like a system command    |
| Software Installation              | `apt install build-essential`                     | Sets up the GCC toolchain the whole project depends on       |

## 中文版說明 (Chinese Version)

> 這一節是 [`docs/Chinese_Study_Guide.md`](docs/Chinese_Study_Guide.md) 的完整內容，直接放在這裡方便閱讀；該檔案本身也保留著，單獨開啟一樣看得到。

這份指南把專案的 15 張投影片，逐頁用中文解釋「這張在講什麼」、「你要表達的重點」，幫助你在用英文上台報告之前，先完全搞懂自己要說的內容。

**課程**：Linux Practicum（Linux實務） ・ **授課教師**：游允帥教授 ・ **班級**：資工一乙
**英文講稿**：約 1,821 字 / 15 頁，對應 18–20 分鐘口頭報告

**怎麼用這份指南**：先看每張卡片最上面「一句話重點」，確認你懂這張投影片在幹嘛；再看「中文詳解」把整個邏輯串起來；最後看「關鍵英文詞彙」，確認這幾個字的意思跟念法你都抓得住——這些字會直接出現在你的英文講稿裡。

### ① 開場與背景（Slide 1–3）

先交代「我是誰、做了什麼、為什麼值得做」，再把專案拆成三個階段。

**01 — Title: Process, Permissions, and PATH**

一句話重點：開場自我介紹：這是 Linux 實務期末口頭報告（佔總成績 20%），主題是用 C 語言寫一支能處理訊號（signal）的終端機程式，並在搭載 ARM64 的 Ubuntu 上完成與測試。

中文詳解：說明你的開發環境：MacBook Air（M5）透過 VMware Fusion 跑 Ubuntu 26.04 LTS 的 ARM64 版本，整個專案的撰寫、編譯、測試都在這台虛擬機上完成。開場白就是跟老師、同學說清楚「我是誰、我做了什麼、環境是什麼」，之後幾分鐘會依序說明選這個題目的原因、做了什麼、以及跟課程內容的關聯。

關鍵英文詞彙：`signal handling`（訊號處理）・`virtual machine (VM)`（虛擬機）・`ARM64 / aarch64`（蘋果 M 系列晶片同家族的處理器架構）

**02 — Why Linux Is More Than "Just an OS"**

一句話重點：說明為什麼 Linux 值得深入研究——因為它開放、可高度客製化，而且是伺服器、雲端、IoT 背後真正在跑的系統。

中文詳解：三個重點依序說：①開放且每一層都能被檢視、改寫，從 shell 到 kernel 都能客製化；②真實世界都在用——伺服器、雲端基礎設施、嵌入式裝置、IoT 幾乎都跑 Linux；③對行程（process）與資源有精細控制，訊號、權限、環境變數讓工程師能精準掌控，這正是這個專案要示範的重點。可以補一句：這學期教的指令、軟體安裝、檔案管理、帳號群組、行程控制這些單元，你想用「一個專案」把它們串在一起，而不是各自分開準備應付考試。

關鍵英文詞彙：`kernel`（作業系統核心）・`shell`（命令列介面殼層）・`process`（行程／處理程序）・`customizable`（可客製化的）

**03 — Project Overview**

一句話重點：專案分成三大階段——訊號處理、檔案權限、PATH 環境變數——分別對應課程的三個單元。

中文詳解：Stage 1：攔截 `SIGINT`（也就是 Ctrl+C）讓程式安全關閉，而不是直接當機；Stage 2：用 `chmod` 控制誰可以讀 / 寫 / 執行這支程式；Stage 3：把程式註冊進 `PATH`，讓它可以像系統內建指令一樣，在任何資料夾下直接執行。再強調一次開發環境：MacBook Air M5 → VMware Fusion → Ubuntu 26.04 LTS（ARM64 / aarch64）——這個環境本身後面會提到也是一段小冒險（troubleshooting）。

關鍵英文詞彙：`SIGINT`（中斷訊號，按 Ctrl+C 時系統送出的訊號）・`chmod`（change mode，改變檔案權限的指令）・`PATH`（環境變數，決定 shell 去哪裡找指令）

### ② Stage 1 — 訊號處理（Process & Signals）

先看「沒處理」的預設行為，再看自己的程式怎麼攔截，最後延伸到 kill 指令跟 SIGKILL。

**04 — First, What Happens By Default?**

一句話重點：對照組：沒有處理函式的程式一按 Ctrl+C 就瞬間消失；有自訂處理函式的程式則會先印訊息、自己決定怎麼結束。

中文詳解：在 Linux 裡，按 Ctrl+C 會對正在執行的行程送出 `SIGINT` 訊號。如果程式沒有特別處理，核心（kernel）的預設動作就是立刻終止該行程——不清理資源、不存狀態、什麼訊息都不印。左邊的 `plain_demo` 就是這樣，一按就消失。右邊的 `signal_demo` 註冊了自己的處理函式（handler），所以會先執行自己的程式碼——印出訊息、用自己的方式結束。這張投影片要傳達的核心概念是：**一個行程可以自己決定怎麼回應訊號，而不是永遠接受核心的預設處理**，接下來所有內容都圍繞這個概念。

關鍵英文詞彙：`default action`（預設行為）・`handler`（處理函式）・`terminate`（終止程式）

**05 — Stage 1 核心示範**

一句話重點：展示核心程式碼 `signal(SIGINT, handle_sigint)`，讓程式攔截 Ctrl+C 並安全關閉，而不是被系統強制殺掉。

中文詳解：用 `signal.h` 標頭檔，`signal(SIGINT, handle_sigint)` 這行是在告訴核心：「使用者按 Ctrl+C 時不要直接殺掉我，改成呼叫我自己的函式」。核心內部其實幫每個行程維護一張「訊號處置表」，註冊處理函式只是把表格裡 `SIGINT` 那一列，從「預設動作」改成「呼叫這個函式」。實機示範：程式不斷印 `Running...`，按下 Ctrl+C 後畫面不會直接消失，而是印出自訂訊息 `Caught SIGINT` 跟 `Running safe shutdown`，再用 `exit(0)` 自己正常結束，而不是被核心強制殺死。這跟真正的伺服器軟體在關機前先存檔、關閉網路連線，是同一種機制。

關鍵英文詞彙：`signal disposition table`（訊號處置表）・`exit(0)`（以狀態碼 0 正常結束程式）・`graceful shutdown`（優雅 / 安全關閉）

**06 — Going Further: Signals Beyond the Keyboard**

一句話重點：訊號不只來自鍵盤——任何行程都能用 `kill` 指令對另一個行程送出真正的訊號；但 `SIGKILL`（強制終止）永遠無法被攔截。

中文詳解：這是進階示範，重點是讓評審知道你懂得更深入。程式同時註冊 `SIGINT` 跟 `SIGTERM` 兩種訊號的處理函式，並用 `getpid()` 印出自己的行程編號（PID），方便另一個終端機視窗對它下指令。示範時開兩個終端機：終端機 A 執行程式並顯示 PID；終端機 B 下 `kill -SIGINT <PID>` 跟 `kill -SIGTERM <PID>`，可以看到程式反應跟按 Ctrl+C 一樣，都被成功攔截處理。特別強調 **SIGKILL（訊號編號 9）是例外**——這個訊號無法被攔截、阻擋或忽略，是核心保證「不管程式怎麼想都強制關閉」的手段，這也是為什麼 `kill -9` 常被當成程式當掉時的最後手段。

關鍵英文詞彙：`PID / getpid()`（行程識別碼／取得自己的 PID）・`SIGTERM`（較客氣的終止訊號）・`SIGKILL`（強制訊號，無法攔截）

### ③ Stage 2 — 檔案權限（File Permissions）

先用 chmod 示範權限擋住 / 放行程式，再補符號式寫法跟「擁有權」的差別。

**07 — Stage 2 — File Permissions**

一句話重點：每個檔案對「擁有者、群組、其他人」分別有 read / write / execute 三種權限；拿掉執行權限後程式會被拒絕執行，加回去就能跑。

中文詳解：用 `-rwxr-xr-x` 這組符號解釋：第一組 `rwx` 是 **owner 擁有者** 的權限（可讀可寫可執行）；接著 `r-x` 是 **group 群組** 的權限（可讀可執行）；最後 `r-x` 是 **others 其他人** 的權限。現場示範：先 `chmod 644` 把執行權拿掉，再執行 `./signal_demo`，畫面出現 `Permission denied`（權限被拒絕）；接著 `chmod 755` 把權限加回去，程式就能正常執行。數字 644、755 其實是把 read(4) + write(2) + execute(1) 加總，分別代表三組人的權限。這套機制正是用來保護系統檔案、確保多人共用的伺服器上不是每個使用者都能任意修改或執行每個檔案。

關鍵英文詞彙：`owner / group / others`（擁有者／群組／其他人）・`read(4) write(2) execute(1)`（讀／寫／執行的數字代號）・`Permission denied`（權限被拒絕）

**08 — Two Ways to Say the Same Thing**

一句話重點：權限除了用數字（755）表示，也能用「符號式」寫法（`u+x`）表示，兩者改的是同一組位元；而「誰擁有這個檔案」是另一套獨立但相關的機制。

中文詳解：符號式寫法讀起來像一句話：先寫「對象」——`u`=owner擁有者、`g`=group群組、`o`=others其他人、`a`=all所有人，再寫「動作」——`+`加、`-`減、`=`設定為，最後寫「權限」`r/w/x`。例如 `chmod u+x file` 就是「幫擁有者加上執行權」，效果跟數字寫法 `744` 一樣；`chmod g-w file` 是「拿掉群組的寫入權」，等於 `644`。另外要區分「權限」跟「擁有權」是兩回事：`ls -l` 看到的 `-rwxr-xr-x` 後面接著的兩欄（例如 `user314 user314`）才是「擁有者」跟「擁有群組」，這跟前面 `rwx` 的「權限」設定是分開但互相配合的系統。`chown` 能改擁有者，`chgrp` 能改擁有群組。

關鍵英文詞彙：`symbolic notation`（符號式表示法）・`u / g / o / a`（owner／group／others／all 的縮寫）・`chown / chgrp`（改變擁有者／擁有群組的指令）・`ownership`（擁有權）

### ④ Stage 3 — PATH 環境變數

先動手把程式變成「系統指令」，再解釋 PATH 底層到底怎麼運作。

**09 — Stage 3 — Environment Variable PATH**

一句話重點：`PATH` 這個環境變數決定了 shell 去哪些資料夾找你打的指令——這就是為什麼打 `ls` 或 `gcc` 直接就能用的原因。你示範把自己寫的程式也變成這樣的「系統指令」。

中文詳解：平常執行自己編譯的程式，一定要在檔名前面加 `./`，而且要在程式所在的資料夾裡才行——這是 Linux 避免你不小心執行到目前資料夾裡來路不明檔案的保護機制。四個步驟把程式變成「真正的系統指令」：① `mkdir -p ~/my_cmds` 建立自己的程式資料夾；② `mv signal_demo ~/my_cmds/` 把編譯好的程式搬過去；③ `echo 'export PATH="$HOME/my_cmds:$PATH"' >> ~/.bashrc`，把這個資料夾加進 PATH，寫進 `.bashrc` 這個「每次開 shell 都會自動讀取」的設定檔；④ `source ~/.bashrc` 重新載入設定，不用重開機就生效。做完之後，就算切到 `/tmp` 這種完全不相干的資料夾，直接打 `signal_demo`（不用 `./`、不用完整路徑）也能執行，效果跟系統內建指令一模一樣。

關鍵英文詞彙：`~/.bashrc`（使用者的 shell 啟動設定檔）・`source`（重新載入設定檔讓它立刻生效）・`export PATH`（把新路徑加進 PATH 環境變數）

**10 — Under the Hood: How the Shell Finds a Command**

一句話重點：`PATH` 其實就是一串用冒號分隔的資料夾清單，shell 會「由左到右」依序搜尋，找到第一個相符的檔案就執行它。

中文詳解：打 `echo $PATH` 會看到一整串用冒號分開的路徑，例如 `/home/user314/my_cmds:/usr/local/bin:/usr/bin:/bin:/usr/games`。當你打一個不含斜線的指令名稱時，shell 不是搜尋整個硬碟，而是照這個清單「由左到右」一個一個資料夾去找，找到第一個存在且可執行的檔案就直接執行它——這也是為什麼順序很重要：示範裡把自己的資料夾加在 PATH 最後面，所以是最後才被檢查；如果當初加在最前面，自己的 `signal_demo` 甚至可能比系統內建的同名指令更早被找到、搶先執行。兩個實用指令：`which signal_demo` 會告訴你「實際上會執行哪一個檔案」的完整路徑；`type signal_demo` 效果類似，但還會告訴你這是不是 shell 內建指令或別名（alias），而不是真正的檔案。這整套查找機制，就是這學期打過的每一個指令（`ls`、`gcc`、`apt`……）背後在用的同一套東西。

關鍵英文詞彙：`colon-separated list`（用冒號分隔的清單）・`which / type`（查詢指令實際路徑的兩個指令）・`alias`（別名）・`built-in command`（shell 內建指令）

### ⑤ 加分內容與總結（Slide 11–15）

架構驗證、誠實分享踩過的坑、課程對照表、重點整理、結尾致謝。

**11 — Bonus — Verifying the ARM64 Architecture**

一句話重點：用 `uname -m` 和 `file` 指令證明這台虛擬機真的跑在 ARM64（aarch64）架構上，跟蘋果 M 系列晶片同一家族，而不是傳統的 x86。

中文詳解：`uname -m` 印出 `aarch64`，代表目前系統的 CPU 架構是 ARM64；對編譯好的 `signal_demo` 執行 `file` 指令，結果顯示它是 `ELF 64-bit ... ARM aarch64` 格式的執行檔，而不是 x86 格式。要強調一個重要觀念：C 語言的「原始碼」完全跨平台——同一份 `signal.h` 的程式碼拿到 Intel 伺服器上編譯，一行都不用改；但「編譯完成的執行檔（binary）」卻是跟特定 CPU 架構綁死的，在這台 ARM64 機器上編譯出來的執行檔，沒辦法直接複製到 x86 機器上執行。

關鍵英文詞彙：`uname -m`（查詢 CPU 架構的指令）・`ELF`（Linux 執行檔的標準格式）・`architecture-specific`（與特定架構綁定的）

**12 — Development Journey: Challenges We Solved**

一句話重點：誠實分享開發過程中遇到的環境問題，強調「真正的 Linux 實作不只是寫程式，排除環境問題本身就是重要的一課」。

中文詳解：照投影片四個問題，用自己的話簡短帶過：①VMware 每次開機都抱怨找不到安裝用的 ISO 光碟——後來才懂 **Suspend（暫停）** 跟真正的 **Shut Down（關機）** 不一樣，VMware 在虛擬機沒有「完全關機」前會鎖住硬體設定；②Mac 鍵盤沒有實體 Ctrl / Alt 鍵，導致虛擬機裡 `Ctrl+Alt+T` 這類快捷鍵沒反應，後來把 Control 對應 Ctrl、Option 對應 Alt，並改用 Activities 搜尋當備用方法；③剛裝好系統時 `curl` 這類指令找不到，要學會分辨「套件真的沒裝」跟「PATH 還沒重新載入」這兩種狀況，先裝好 curl、再更新 `~/.bashrc`；④想在 Mac 跟 Ubuntu 虛擬機之間互相複製貼上，裝了 `open-vm-tools-desktop` 之後才真正打通 host（Mac）跟 guest（虛擬機）之間的剪貼簿共用功能。這段能讓報告更有真實感，展現解決問題的過程，不只是成果。

關鍵英文詞彙：`Suspend vs. Shut Down`（暫停 vs. 真正關機）・`open-vm-tools`（讓虛擬機與主機互通剪貼簿的工具）・`troubleshooting`（排除問題）

**13 — Mapping to the Course Syllabus**

一句話重點：用一張表格，把專案裡每一步對應回課程教過的單元，證明這不是隨便做的小技巧，而是紮實地把學過的東西串起來。

中文詳解：四行對照：「行程與訊號」對應 `signal(SIGINT, handler)` 攔截 Ctrl+C，重點是能優雅關閉而不是直接當機；「檔案權限與擁有權」對應 `chmod 644/755/u+x`、`chown`、`chgrp`，重點是多人共用系統的存取控制基礎；「PATH 環境變數」對應把程式加進 `~/.bashrc` 的 PATH，加上 `which` / `type` 指令，重點是讓任何工具都能像系統指令一樣全域使用；「軟體安裝」對應用 `apt install build-essential` 安裝 GCC 工具鏈，重點是這是整個專案的起點——沒先裝好 GCC，後面什麼都做不了。報告時可以強調：每一項技術選擇都對應課程的一個單元，不是為了炫技而加的東西。

關鍵英文詞彙：`build-essential`（Ubuntu 上包含 gcc 等編譯工具的套件）・`toolchain`（寫程式到編譯需要的一整套工具）

**14 — Key Takeaways**

一句話重點：總結：一支小小的 C 程式同時展示了訊號、權限、擁有權、PATH 四個 Linux 核心機制，而且這些概念跟 Docker、伺服器、IoT 裝置背後的原理是一樣的。

中文詳解：可以用四句話收尾：①這個專案用一支 C 程式同時示範了訊號、權限、擁有權、PATH 環境變數四個機制；②訊號不只是鍵盤觸發的——任何行程都能用 `kill` 通知另一個行程，但 `SIGKILL` 永遠能凌駕程式自己的意願強制結束它；③這些不只是課堂練習，Docker 容器、伺服器、IoT 裝置背後用的就是同一套行程隔離、權限控制、環境設定的概念；④在 ARM64（透過 VMware Fusion 跑在蘋果 Silicon 上）測試過，證明這些概念在現代非 x86 硬體上一樣成立。

關鍵英文詞彙：`Docker container`（容器）・`process isolation`（行程隔離）・`non-x86 hardware`（非 x86 架構的硬體）

**15 — Thank You / Q&A**

一句話重點：結尾致謝、開放提問。可以用一句話收尾：「這個專案把 Ctrl+C 這個大家每天按上千次的按鍵，變成了認識訊號、權限、擁有權、PATH 這四個課程單元的入口」。

中文詳解：簡單謝謝大家聆聽，歡迎針對訊號處理程式碼、kill 指令示範、權限與擁有權模型、或 PATH 的運作方式提問。這張不需要太多內容，重點是態度自然、眼神交流，準備好回答前面任何一張投影片的追問即可。

關鍵英文詞彙：`Q&A`（問答時間）・`recap`（簡短總結）

### 全部關鍵詞彙一次看

| 英文 | 中文意思 |
|---|---|
| process | 行程／處理程序 |
| signal | 訊號 |
| SIGINT | 中斷訊號（Ctrl+C 觸發） |
| SIGTERM | 較客氣的終止訊號 |
| SIGKILL | 強制終止訊號，無法攔截 |
| handler | （訊號的）處理函式 |
| kernel | 作業系統核心 |
| signal disposition table | 訊號處置表 |
| graceful shutdown | 優雅／安全關閉 |
| PID / getpid() | 行程識別碼／取得自己的 PID |
| chmod | 改變檔案權限的指令 |
| chown / chgrp | 改變擁有者／擁有群組的指令 |
| owner / group / others | 擁有者／群組／其他人 |
| symbolic notation | 符號式權限寫法（如 u+x） |
| ownership | 擁有權 |
| PATH | 決定 shell 去哪找指令的環境變數 |
| ~/.bashrc | shell 啟動設定檔 |
| source | 重新載入設定檔 |
| which / type | 查詢指令實際路徑的指令 |
| alias | 別名 |
| uname -m | 查詢 CPU 架構的指令 |
| ARM64 / aarch64 | 蘋果 M 系列晶片同家族的處理器架構 |
| ELF | Linux 執行檔的標準格式 |
| build-essential | Ubuntu 的編譯工具套件（含 gcc） |
| toolchain | 工具鏈 |
| Docker container | 容器 |

## License

[MIT](LICENSE)
