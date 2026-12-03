# 新手實作教學 (Hands-On Tutorial)

這份教學是給**組員**用的：不用先懂 Linux，照著打一遍，就能在自己的機器上重現整個專案，順便搞懂每一步在幹嘛。跟 [`README.md`](../README.md) / [`README.zh-TW.md`](../README.zh-TW.md) 用的是同一份程式碼，跑出來的結果會完全一致。

## 開始之前

照 [README 的「環境需求」](../README.zh-TW.md#環境需求)：

- **Linux** 或 **macOS**：直接打開終端機就能開始
- **Windows**：先照 README 說明裝好 **WSL**，打開裡面的 Ubuntu，再從下面第 1 步開始

---

## 1. 安裝 GCC（編譯器）

```sh
sudo apt update
sudo apt install build-essential
```

> **這在做什麼：** `gcc` 是把 C 語言原始碼轉成電腦看得懂的執行檔的編譯器，`build-essential` 是 Ubuntu 上一整包常用編譯工具的集合。如果你用的是 macOS，改成執行 `xcode-select --install` 就好，不用這兩行。

## 2. 把專案抓下來

```sh
git clone https://github.com/user3141596/linux-signal-handling-demo.git
cd linux-signal-handling-demo
```

> **這在做什麼：** `git clone` 把整個專案（程式碼、README、簡報）複製到你自己的電腦上，`cd` 進去那個資料夾，接下來的指令都要在這個資料夾裡執行。

## 3. 編譯程式

```sh
make
```

> **這在做什麼：** `make` 會讀取專案裡的 `Makefile`，自動幫你跑編譯指令，產生 `signal_demo` 跟 `plain_demo` 兩個可執行檔。跑完之後，打 `ls` 應該能看到這兩個新檔案。

## 4. 執行並按 Ctrl+C 測試

```sh
./signal_demo
```

畫面會持續印 `Running...`，這時候**按下 `Ctrl+C`**，應該會看到：

```text
Caught SIGINT (Ctrl+C)
Running safe shutdown...
```

而不是程式直接消失、什麼都不印。

> **這在做什麼：** 這就是整個專案的核心——程式自己攔截了 Ctrl+C 送出的 `SIGINT` 訊號，決定要怎麼結束，而不是被系統直接強制關掉。

## 5. 權限示範（chmod）

```sh
chmod 644 signal_demo
./signal_demo      # 會出現 Permission denied
chmod 755 signal_demo
./signal_demo      # 恢復正常執行，記得按 Ctrl+C 結束它
```

> **這在做什麼：** `chmod 644` 拿掉了「執行權限」，所以系統會拒絕執行這個檔案；`chmod 755` 把執行權限加回來，程式就能再跑一次。這是 Linux 控制「誰可以執行哪個檔案」的方式。

## 6. PATH 設定

```sh
mkdir -p ~/my_cmds
cp signal_demo ~/my_cmds/
echo 'export PATH="$HOME/my_cmds:$PATH"' >> ~/.bashrc
source ~/.bashrc
cd /tmp
signal_demo
```

> **這在做什麼：** 前四行把程式複製到一個自己的資料夾，並把那個資料夾加進 `PATH`（shell 搜尋指令的清單）。最後兩行切到一個完全不相干的資料夾（`/tmp`），直接打 `signal_demo`（不用 `./`、不用完整路徑）也能執行——證明它現在跟 `ls`、`gcc` 一樣，變成一個「系統指令」了。記得按 `Ctrl+C` 結束它。

## 7. 架構驗證

```sh
uname -m
file ~/my_cmds/signal_demo
```

> **這在做什麼：** `uname -m` 顯示目前系統的 CPU 架構（例如 `aarch64` 或 `x86_64`）；`file` 顯示編譯出來的執行檔是哪種架構的格式。這一步只是用來證明：原始碼可以跨平台編譯，但編譯好的執行檔是跟特定架構綁定的。

---

## 完成

跑完以上七步，你就在自己的機器上，從零重現了整個專案：編譯、訊號攔截、權限控制、PATH 設定、架構驗證，一次做過一遍。更完整的原理說明可以回去看 [`README.zh-TW.md`](../README.zh-TW.md) 的「原理說明」章節，或 [`Chinese_Study_Guide.md`](Chinese_Study_Guide.md) 的逐頁簡報解說。
