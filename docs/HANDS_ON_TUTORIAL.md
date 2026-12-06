# 新手實作教學 (Hands-On Tutorial)

這份教學是給**組員**用的，教你怎麼**從零自己打出這個程式**，而不是直接下載現成的檔案來用——照著打一遍，程式、編譯、權限、PATH 設定全部自己動手做一次，才會真的搞懂每一步在幹嘛。打完之後，你寫出來的程式會跟這個 repo 的 [`src/signal_demo.c`](../src/signal_demo.c) 是一樣的。

## 開始之前

照 [README 的「環境需求」](../README.zh-TW.md#環境需求)：

- **Linux** 或 **macOS**：直接打開終端機就能開始
- **Windows**：先照 README 說明裝好 **WSL**，打開裡面的 Ubuntu，再從下面第 1 步開始

---

## 1. 打開終端機

## 2. 安裝 GCC（編譯器）

```sh
sudo apt update
sudo apt install build-essential
```

> **這在做什麼：** `gcc` 是把 C 語言原始碼轉成電腦看得懂的執行檔的編譯器，`build-essential` 是 Ubuntu 上一整包常用編譯工具的集合。如果你用的是 macOS，改成執行 `xcode-select --install` 就好。

## 3. 確認安裝結果與系統架構

```sh
gcc --version
uname -m
```

> **這在做什麼：** 確認 GCC 真的裝好了，`uname -m` 順便看一下自己機器的 CPU 架構（例如 `aarch64` 或 `x86_64`），後面第 9 步會再用到。

## 4. 自己動手打程式碼

```sh
mkdir signal-demo-practice
cd signal-demo-practice
nano signal_demo.c
```

把下面這份程式碼完整打一遍（或複製貼上也可以，但手打一次印象會更深）：

```c
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void handle_signal(int sig) {
    if (sig == SIGINT)
        printf("\nCaught SIGINT (Ctrl+C)\n");
    else if (sig == SIGTERM)
        printf("\nCaught SIGTERM (kill)\n");

    printf("Running safe shutdown...\n");
    exit(0);
}

int main(void) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    printf("PID: %d\n", getpid());
    printf("Running. Press Ctrl+C, or from another terminal run "
           "'kill -SIGINT %d' or 'kill -SIGTERM %d'...\n",
           getpid(), getpid());

    while (1) {
        printf("Running...\n");
        sleep(1);
    }

    return 0;
}
```

存檔離開：`Ctrl+O` → `Enter` → `Ctrl+X`

> **這在做什麼：** `signal(SIGINT, handle_signal)` 這行告訴系統：「使用者按 Ctrl+C 時不要直接殺掉我，改成呼叫 `handle_signal` 這個函式」。`getpid()` 印出自己的行程編號（PID），等一下第 6 步會用到。

## 5. 編譯程式

```sh
gcc signal_demo.c -o signal_demo
```

> **這在做什麼：** 把剛剛打的原始碼編譯成一個叫 `signal_demo` 的可執行檔。打 `ls` 應該能看到這個新檔案。

## 6. 執行並測試 Ctrl+C

```sh
./signal_demo
```

畫面會印出自己的 PID，然後持續印 `Running...`，這時候**按下 `Ctrl+C`**，應該會看到：

```text
Caught SIGINT (Ctrl+C)
Running safe shutdown...
```

而不是程式直接消失、什麼都不印。

想體驗進階版，可以開**第二個終端機視窗**，對剛剛印出來的 PID 送訊號（例如 PID 是 4821）：

```sh
kill -SIGTERM 4821
```

會看到第一個視窗印出 `Caught SIGTERM (kill)`，效果跟按 Ctrl+C 一樣。

> **這在做什麼：** 這就是整個專案的核心——程式自己攔截了 `SIGINT` / `SIGTERM` 訊號，決定要怎麼結束，而不是被系統直接強制關掉。

## 7. 權限示範（chmod）

```sh
chmod 644 signal_demo
./signal_demo      # 會出現 Permission denied
chmod 755 signal_demo
./signal_demo      # 恢復正常執行，記得按 Ctrl+C 結束它
```

> **這在做什麼：** `chmod 644` 拿掉了「執行權限」，所以系統會拒絕執行這個檔案；`chmod 755` 把執行權限加回來，程式就能再跑一次。這是 Linux 控制「誰可以執行哪個檔案」的方式。

## 8. PATH 設定

```sh
mkdir -p ~/my_cmds
cp signal_demo ~/my_cmds/
echo 'export PATH="$HOME/my_cmds:$PATH"' >> ~/.bashrc
source ~/.bashrc
cd /tmp
signal_demo
```

> **這在做什麼：** 前四行把程式複製到一個自己的資料夾，並把那個資料夾加進 `PATH`（shell 搜尋指令的清單）。最後兩行切到一個完全不相干的資料夾（`/tmp`），直接打 `signal_demo`（不用 `./`、不用完整路徑）也能執行——證明它現在跟 `ls`、`gcc` 一樣，變成一個「系統指令」了。記得按 `Ctrl+C` 結束它。

## 9. 架構驗證

```sh
uname -m
file ~/my_cmds/signal_demo
```

> **這在做什麼：** 再次確認系統架構，並用 `file` 看編譯出來的執行檔是哪種格式。這一步用來證明：原始碼可以跨平台編譯，但編譯好的執行檔是跟特定架構綁定的。

---

## 完成

跑完以上九步，你就從零自己打出了一個會處理 Linux 訊號、權限、PATH 的程式，不是用別人現成的檔案。想比較一下跟原本 repo 裡的版本是不是一樣，可以參考 [`src/signal_demo.c`](../src/signal_demo.c)。更完整的原理說明可以看 [`README.zh-TW.md`](../README.zh-TW.md) 的「原理說明」章節，或 [`Chinese_Study_Guide.md`](Chinese_Study_Guide.md) 的逐頁簡報解說。

## 加碼：更進階的示範

想看一個「真的在做事」的程式怎麼用訊號做安全關閉、強制退出、即時查詢進度，可以接著玩玩 `data_logger` 跟 `data_logger_unsafe`（repo 裡已經寫好了，`make` 就會一起編譯出來）。完整操作步驟跟為什麼這樣設計，請看 [`README.zh-TW.md`](../README.zh-TW.md#進階示範安全資料紀錄程式) 的「進階示範：安全資料紀錄程式」章節。
