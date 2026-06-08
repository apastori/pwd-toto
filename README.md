# pwd-toto

GNU Core Utilities–compatible `pwd` in C11. Prints the absolute path of the
current working directory to stdout (one line plus newline) and exits
immediately. Path output uses a single `write(2)` on the success path.

## Build

```sh
make              # release binary: pwd-toto
make debug        # pwd-toto-debug (ASan/UBSan)
make test         # build and run tests/test_core
make clean        # remove build artefacts
make install      # install to /usr/local/bin (Linux/macOS)
```

**Linux / WSL:**

```sh
make clean && make && make test
```

**Windows:** Git Bash or MSYS2 **UCRT64** with MinGW gcc on `PATH`:

```sh
pacman -S make mingw-w64-ucrt-x86_64-gcc   # once
make clean && make && make test
```

The Makefile probes for `<unistd.h>` at compile time. When the probe
succeeds, the binary uses POSIX `getcwd()` / `getenv("PWD")`. When it
fails, the build defines `PWD_TOTO_WIN32_LOOKUP` and uses
`GetCurrentDirectoryA()`. Put `/c/msys64/ucrt64/bin` early on `PATH` in
Git Bash so the probe selects the full UCRT64 toolchain.

The native Windows executable (`pwd-toto` or `pwd-toto.exe`) runs in
UCRT64, Git Bash, cmd, and PowerShell.

## Usage

| Invocation | Behaviour |
|---|---|
| `pwd-toto` | Print CWD in logical mode (default), exit 0 |
| `pwd-toto -L` | Logical: print `$PWD` if valid, else `getcwd()` fallback |
| `pwd-toto -P` | Physical: `getcwd()` on Linux/WSL; on native Windows resolves symlinks/junctions to the on-disk path |
| `pwd-toto -L -P` | Physical path (`-P` wins as last flag) |
| `pwd-toto --help` / `--h` | Usage on stdout, exit 0 |
| `pwd-toto --version` / `--v` | `pwd-toto <version>` on stdout, exit 0 |
| `pwd-toto foo` | Error on stderr + hint, exit 1 |

On native Windows, `-L` may show the path used to `cd` (including symlink
or junction directory names); `-P` resolves those to the canonical on-disk
path. In Git Bash (`MSYSTEM` set), `-L` trusts `$PWD` and prints it as
`C:\...`, so native `mklink` symlinks show the link path while `-P` still
resolves to the target. The Win32 lookup build (`unistd.h` absent) has no
`$PWD` distinction for `-L` except under Git Bash/MSYS2. `--help` anywhere
in `argv` wins over `--version` and mode flags. Unknown flags or extra
positional arguments are rejected with an error.

**Manual symlink smoke — CMD/PowerShell (elevated shell or Developer Mode):**

```sh
mkdir C:\tmp\real
mklink /D C:\tmp\link C:\tmp\real
cd C:\tmp\link
./pwd-toto      # expect: C:\tmp\link
./pwd-toto -P   # expect: C:\tmp\real
```

**Manual symlink smoke — Git Bash (native `mklink` symlink):**

```sh
# Create link once in CMD/PowerShell: mklink /D C:\tmp\link C:\tmp\real
cd /c/tmp/link
./pwd-toto      # expect: C:\tmp\link
./pwd-toto -L   # expect: C:\tmp\link
./pwd-toto -P   # expect: C:\tmp\real
```

## Exit codes

| Code | Meaning |
|------|---------|
| `0` | Success — path printed, or `--help` / `--version` |
| `1` | Error — extra operand, directory resolution failure, or write failure |

System errors on stderr: `pwd-toto: <context>: <reason>`

## Layout

```
pwd-toto/
├── LICENSE.txt
├── c_version.txt
├── Makefile
├── README.md
├── include/
│   ├── pwd_toto.h
│   ├── pwd_toto_emit.h
│   ├── pwd_toto_cli.h
│   └── pwd_toto_lookup.h
├── src/
│   ├── main.c
│   ├── pwd_toto_emit.c
│   ├── pwd_toto_lookup.c
│   └── pwd_toto_cli.c
└── tests/
    ├── test_runner.c
    ├── test_cwd_getcwd.c / .h
    ├── test_cwd_logical.c / .h
    ├── test_cwd_physical.c / .h
    └── test_cwd_win_symlink_physical.c / .h  →  tests/test_core
```

Windows builds without `unistd.h` skip POSIX unit tests (`SKIP:` lines);
`make test` still exits 0. When built with MinGW on Windows (POSIX probe
succeeds), unit tests accept both `/`-prefixed and native `C:\` absolute
paths.
