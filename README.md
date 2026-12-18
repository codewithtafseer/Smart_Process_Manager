# Smart Process Manager (32-bit Fedora compatible)

A lightweight C-based Operating Systems Lab project for Linux/Fedora. The interface is a simple interactive terminal menu, so it does not require GTK or a desktop GUI toolkit.

## Architecture and compatibility

- Designed to compile on 32-bit x86 Linux (`i686`) and also works on 64-bit x86_64 Linux.
- Uses standard C library functions and Linux `/proc` and process APIs.
- No GTK, Qt, Python, database, or external runtime dependency.
- The source is architecture-neutral C; GCC generates a native 32-bit executable when built with a 32-bit GCC toolchain on i686 Fedora.

## Features

1. System dashboard: Linux load averages and RAM usage.
2. Process list: PID, UID, nice value, and process name.
3. Process termination: sends SIGTERM after checking protected PIDs.
4. Priority management: changes nice value from -20 to 19, subject to permissions.
5. Activity log: records successful process-management actions in `activity.log`.

## Requirements

- Fedora Linux i686 (32-bit) or x86_64 (64-bit)
- GCC
- GNU Make

## Install build tools on Fedora

```bash
sudo dnf install gcc make git -y
```

If your Fedora release is end-of-life and its package repositories no longer work, package installation may fail. That is a Fedora repository/support issue, not a project dependency.

## Clone from GitHub

```bash
git clone https://github.com/codewithtafseer/SmartProcessManager.git
cd SmartProcessManager
```

## Build and run

```bash
make
./spm
```

Or build and run with:

```bash
make run
```

Clean the generated executable:

```bash
make clean
```

## Important notes

- Build the program on the target 32-bit Fedora machine to produce a native i686 executable. Do not upload a precompiled binary; GitHub should contain the source code and Makefile.
- Do not run the program with `sudo` for normal monitoring.
- Linux may deny terminating or reprioritizing processes owned by another user. This is expected permission behaviour.
- Process termination sends SIGTERM; it does not force-kill a process.
- CPU information is presented as load averages, not a percentage-based CPU meter.
- This is an educational Operating Systems Lab project, not a production process supervisor.

## Team

- Tafseer Abbas — 72369
- M. Mahin Noor — 72458
- Zunaira Aftab — roll number to be added
