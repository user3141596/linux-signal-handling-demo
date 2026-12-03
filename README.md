# Linux Signal Handling, Permissions & PATH Demo

**English** · [繁體中文](README.zh-TW.md)

A small C project that demonstrates three core Linux mechanisms in one terminal program: **signal handling**, **file permissions**, and the **`PATH` environment variable**. Built and tested on Ubuntu 26.04 LTS (ARM64 / `aarch64`) running in a VM on a MacBook Air (M5).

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

This project uses POSIX APIs (`signal.h`, `unistd.h`, `chmod`-style permissions), so it runs natively on any Unix-like system:

| Platform | Support | Notes |
|---|---|---|
| **Linux** | ✅ Native | Tested on Ubuntu 26.04 LTS, ARM64. GCC: `sudo apt install build-essential` |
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
│   ├── signal_demo.c    # main program: catches SIGINT + SIGTERM, prints its own PID
│   └── plain_demo.c     # baseline program with NO signal handling, for comparison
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
| Process and Signals                | `signal(SIGINT, handler)` catches `Ctrl+C`        | Graceful shutdown instead of an abrupt crash                |
| File Permissions & Ownership       | `chmod 644/755/u+x`, `chown`, `chgrp`             | Access control fundamentals for multi-user systems           |
| Environment Variable `PATH`        | `export PATH` in `~/.bashrc`, `which` / `type`    | Makes any tool globally accessible, like a system command    |
| Software Installation              | `apt install build-essential`                     | Sets up the GCC toolchain the whole project depends on       |

## License

[MIT](LICENSE)
