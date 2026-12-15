# Linux Signal Handling, Permissions & PATH Demo

**English** · [繁體中文](README.zh-TW.md)

A small C project that demonstrates three core Linux mechanisms in one terminal program: **signal handling**, **file permissions**, and the **`PATH` environment variable**. Built and tested on Ubuntu 26.04 LTS (ARM64 / `aarch64`) in VMware Fusion on a MacBook Air (M5), and on Ubuntu 22.04 LTS (x86_64) in VirtualBox on a Windows laptop.

This started as the final project for a Linux Practicum (Linux實務) course, but every concept here — catching signals, controlling file permissions, and registering a command in `PATH` — applies to everyday Linux system administration and systems programming.

## Table of Contents

- [Why this project?](#why-this-project)
- [Features](#features)
- [Demo](#demo)
- [Requirements](#requirements) — Linux, macOS, and Windows (via WSL)
- [Build & Run](#build--run)
- [Install it as a system command](#install-it-as-a-system-command-path-demo)
- [How It Works](#how-it-works)
- [Project Structure](#project-structure)
- [Course Context](#course-context)
- [Advanced Demo: Safe Data Logging](#advanced-demo-safe-data-logging)
- [License](#license)

## Why this project?

Linux courses usually teach commands, permissions, process control, and environment variables as separate topics. This project ties several of them together the way a real Linux user (or a backend engineer deploying a server) actually would: one program that reacts safely to `Ctrl+C`, ships with the right permissions, and installs itself like a real system command.

## Features

- Catches `SIGINT` (`Ctrl+C`) and `SIGTERM` (`kill <pid>`) instead of letting the process die silently with no cleanup
- A baseline program (`plain_demo`) with no signal handling, to show the default kernel behavior for comparison
- Demonstrates both numeric (`chmod 755`) and symbolic (`chmod u+x`) permission changes
- Shows how to register a program in `PATH` so it behaves like a built-in command (`ls`, `gcc`, etc.)
- Verified to build and run unchanged on both ARM64 (`aarch64`) and x86_64 with the same Makefile
- **Advanced:** [`data_logger`](#advanced-demo-safe-data-logging) — a program that writes data continuously and supports a safe Ctrl+C shutdown, a forced double-Ctrl+C quit, and a live progress query over `SIGUSR1`, compared against an unhandled baseline that loses data
- **Advanced+:** [`data_logger_plus`](#going-further-data_logger_plus) — adds a safe shutdown on `kill` (`SIGTERM`), a save-without-stopping checkpoint (`SIGUSR2`), and a save-then-pause / resume cycle (`Ctrl+Z` → `fg`)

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

This project uses POSIX APIs (`signal.h`, `unistd.h`, `chmod`-style permissions), so it runs natively on any Unix-like system:

| Platform | Support | Notes |
|---|---|---|
| **Linux** | ✅ Native | Tested on Ubuntu 26.04 LTS (ARM64) and Ubuntu 22.04 LTS (x86_64). GCC: `sudo apt install build-essential` |
| **macOS** | ✅ Native | macOS is POSIX-based — no VM needed. Install Xcode Command Line Tools: `xcode-select --install`, then `gcc`/`clang` and every command below work the same |
| **Windows** | ⚠️ Via WSL | Plain Windows (cmd/PowerShell) has no `chmod`, no POSIX signals like `SIGTERM`, and a different `PATH` model. Use **[WSL](https://learn.microsoft.com/windows/wsl/install)** to run a real Linux environment instead |

<details>
<summary>Setting up WSL on Windows</summary>

```powershell
wsl --install
```

Restart when prompted, open the installed **Ubuntu** app from the Start menu, and follow the exact same build/run instructions below — every command in this README works unchanged inside WSL.
</details>

## Build & Run

> New to this? [`docs/HANDS_ON_TUTORIAL.md`](docs/HANDS_ON_TUTORIAL.md) walks through every step below with explanations (in Chinese) — handy for teammates running it for the first time.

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
│   ├── signal_demo.c           # catches SIGINT + SIGTERM, prints its own PID
│   ├── plain_demo.c            # baseline program with NO signal handling, for comparison
│   ├── data_logger.c           # advanced demo: safe shutdown, force-quit, live progress query
│   ├── data_logger_unsafe.c    # same workload, NO signal handling — shows real data loss
│   └── data_logger_plus.c      # data_logger + safe kill, save-now checkpoint, save-then-pause/resume
├── docs/
│   ├── Linux_Practicum_Final_Report.pptx   # full slide deck with speaker notes
│   ├── Chinese_Study_Guide.md               # slide-by-slide Chinese explanation (personal study aid)
│   └── HANDS_ON_TUTORIAL.md                 # step-by-step walkthrough for teammates (Chinese)
├── Makefile
├── LICENSE
├── README.md         # this file (English)
└── README.zh-TW.md   # Traditional Chinese version
```

## Course Context

| Course Topic                      | Project Implementation                         | Why It Matters                                            |
|------------------------------------|--------------------------------------------------|-------------------------------------------------------------|
| Process and Signals                | `sigaction` handlers for 6 signals; each handler only sets a flag | Data is saved before the process stops |
| File Permissions & Ownership       | `chmod 644/755/u+x`, `chown`, `chgrp`             | Access control fundamentals for multi-user systems           |
| Environment Variable `PATH`        | `export PATH` in `~/.bashrc`, `which` / `type`    | Makes any tool globally accessible, like a system command    |
| Software Installation              | `apt install build-essential`                     | Sets up the GCC toolchain the whole project depends on       |

## Advanced Demo: Safe Data Logging

The `signal_demo` program above proves a process *can* catch a signal. `data_logger` goes further: it's a small program that does real, continuous work — writing timestamped records to a log file once a second — and uses signals to answer three practical questions:

1. **What happens if I interrupt it safely?** (`Ctrl+C` once)
2. **What happens if I don't want to wait, and need it dead right now?** (`Ctrl+C` twice)
3. **Can I check on it without stopping it?** (`kill -SIGUSR1 <pid>`)

...and `data_logger_unsafe` does the *exact same work* with no signal handling at all, so you can compare what "safe" is actually buying you.

`make` already built both binaries (see [Build & Run](#build--run)).

### 1. The unhandled baseline loses data

```sh
./data_logger_unsafe
```

Let it print a few "Working... record N" lines, then press `Ctrl+C`. The default `SIGINT` action kills the process immediately — including whatever was still sitting in the log file's write buffer, since the file was never `fflush()`'d or `fclose()`'d:

```sh
cat progress_unsafe.log
```

Despite the terminal showing several "Working..." lines, this file is often **empty** or missing the last few records entirely. The data was never lost from the terminal — `stdout` is line-buffered on a real terminal and prints immediately — but the *file* output, which is fully buffered, never made it to disk.

### 2. A single Ctrl+C saves everything

```sh
./data_logger
```

Press `Ctrl+C` once. `data_logger` catches `SIGINT`, stops the loop, and spends a few seconds explicitly saving:

```text
[Signal] SIGINT caught. Saving progress and shutting down safely... (press Ctrl+C again to force quit immediately)
[Shutdown] Saving final data, please wait... (press Ctrl+C again to abort immediately)
[Safe Shutdown] Flushed and saved 7 records to progress_safe.log. Goodbye.
```

```sh
cat progress_safe.log
```

Every record printed to the terminal is in the file. Nothing is missing.

### 3. A second Ctrl+C forces an immediate, unsafe exit

The "saving final data" step above is deliberately not instant — real cleanup (flushing a big buffer, closing a network connection, finishing a database write) rarely is. If you don't want to wait, press `Ctrl+C` again **during that window**:

```text
[Signal] Second SIGINT caught. Forcing immediate exit — any unsaved data will be lost!
```

The process exits immediately via `_exit()`, skipping the `fflush()`/`fclose()` that was about to run. `progress_safe.log` ends up empty — proof that even the "safe" program is only safe if you let its shutdown finish.

### 4. Checking progress without stopping

From a second terminal, using the PID the program printed on startup:

```sh
kill -SIGUSR1 <pid>
```

The running `data_logger` prints its current record count and keeps going — no interruption, no exit:

```text
[Progress] 12 records processed so far (pending flush).
```

### Why this works the way it does

- **Handlers only set flags.** `handle_sigint` and `handle_sigusr1` just set `volatile sig_atomic_t` variables; the main loop does the actual work (checking the flag, printing progress, flushing the file). This matters because most C library functions — including `printf`/`fprintf` — are not guaranteed *async-signal-safe* to call from inside a signal handler.
- **The one exception is the forced quit**, which has to be genuinely immediate rather than waiting for the main loop to notice a flag. Its handler calls `write()` and `_exit()` directly — both of which *are* async-signal-safe — instead of `printf()`/`exit()`.
- **Signal counting, not toggling**, distinguishes the first `Ctrl+C` from the second: a `static volatile sig_atomic_t sigint_count` increments on every `SIGINT`, and the handler branches on whether this is the 1st or a later one.

### Going further: `data_logger_plus`

`data_logger` protects data on `Ctrl+C`, but `kill <pid>` sends `SIGTERM`, which it does not handle, so the default action kills it and the unflushed records are lost:

```text
$ ./data_logger &        # let it write a few records
$ kill <pid>
Terminated
$ wc -l < progress_safe.log
0
```

`data_logger_plus` keeps everything `data_logger` does and adds three things, so the same program shows that signals can **protect data, control the process, and report progress**, not only stop it:

| Signal              | How to send it       | What `data_logger_plus` does                         |
|---------------------|----------------------|------------------------------------------------------|
| `SIGINT`            | `Ctrl+C`             | save everything, then exit safely                    |
| `SIGINT` (2nd)      | `Ctrl+C` again       | force quit now (unsaved data lost)                   |
| `SIGTERM`           | `kill <pid>`         | **new:** same safe shutdown as `Ctrl+C`              |
| `SIGUSR1`           | `kill -USR1 <pid>`   | print written / saved / in-memory counts, keep going |
| `SIGUSR2`           | `kill -USR2 <pid>`   | **new:** save to disk now, keep running              |
| `SIGTSTP`/`SIGCONT` | `Ctrl+Z`, then `fg`  | **new:** save first, pause, then resume              |
| `SIGKILL`           | `kill -9 <pid>`      | cannot be caught, so data is lost (by design)        |

Run it in one terminal and send signals from a second one:

```sh
./data_logger_plus            # terminal A: note the PID it prints
kill -USR1 <pid>              # terminal B: progress, e.g. 8 written, 0 saved
kill -USR2 <pid>              # checkpoint: records are now on disk
wc -l < progress_plus.log     # the file grows while the program keeps running
kill <pid>                    # safe shutdown: every record is saved
```

For pause and resume, press `Ctrl+Z` in terminal A. The program saves first, then stops itself with `raise(SIGSTOP)`; `ps -o stat= -p <pid>` shows `T` and the log stops growing. Type `fg` and it prints `[Resume]` and carries on from the next record.

Why `SIGTSTP` is caught instead of left to the default: the default action stops the process with unsaved data still in memory. Catching it lets the program flush first and then stop for real with `SIGSTOP`, which cannot be caught.

## License

[MIT](LICENSE)
