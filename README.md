# Smart Process Manager (SPM)

A lightweight, terminal-based Operating Systems Lab project written in C.
Designed to compile on older Linux systems, including 32-bit Fedora/i686,
using only GCC and Make. It does not require GTK or other third-party libraries.

## Features
- Display system load averages from `/proc/loadavg`
- Display RAM information from `/proc/meminfo`
- List process IDs and process names from `/proc`
- Send SIGTERM to a process by PID
- Change a process nice value (-20 to 19; permissions apply)
- Record actions in `spm_activity.log`

## Build
```bash
make
```

## Run
```bash
./spm
```
For process priority changes or terminating protected processes, use appropriate
permissions. Use `sudo ./spm` only when required and only on processes you intend
to manage.

## Clean
```bash
make clean
```

## Compatibility
The source uses standard C/POSIX interfaces and Linux `/proc`. Compile on the
target Fedora machine to produce a native executable for its architecture.
On 32-bit Fedora, GCC will produce a 32-bit executable.

## Project layout
```text
SmartProcessManager/
├── Makefile
├── README.md
└── src/
    └── main.c
```
