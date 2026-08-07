# pwd-toto

GNU Core Utilities–compatible `pwd` in C11. Prints the absolute path of the
current working directory to stdout (one line plus newline) and exits
immediately. Path output uses a single `write(2)` on the success path.

## Build

```sh
make              # release binary: ./build/pwd-toto
make debug        # ./build/pwd-toto-debug (ASan/UBSan)
make test         # build and run ./build/tests/test_core
make clean        # removes objects/binaries; keeps build/.gitkeep scaffolding
make install      # install to /usr/local/bin (Linux/macOS)
```

Object files and binaries are written under `build/` (tests under
`build/tests/`). The directories are tracked via `.gitkeep`; artefacts are
gitignored. Source under `src/` and `tests/` is unchanged.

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
succeeds, the binary uses the POSIX branch (`getcwd()`, `$PWD`, `stat`) and,
on native Windows, Win32 APIs for physical-path resolution. When the probe
fails, the build defines `PWD_TOTO_WIN32_LOOKUP` and uses
`GetCurrentDirectoryA()` / `GetFinalPathNameByHandleA()`. Put
`/c/msys64/ucrt64/bin` early on `PATH` in Git Bash so the probe selects the
full UCRT64 toolchain.

The native Windows executable (`build/pwd-toto` or `build/pwd-toto.exe`) runs
in UCRT64, Git Bash, cmd, and PowerShell. Output uses native `C:\...` paths
(with backslashes) on Windows.

## Usage

| Invocation | Behaviour |
|---|---|
| `pwd-toto` | Print CWD in logical mode (default), exit 0 |
| `pwd-toto -L` | Logical path (see platform notes below) |
| `pwd-toto -P` | Physical / canonical on-disk path |
| `pwd-toto -L -P` | Physical path (`-P` wins as last flag) |
| `pwd-toto --help` / `--h` | Usage on stdout, exit 0 |
| `pwd-toto --version` / `--v` | `pwd-toto <version>` on stdout, exit 0 |
| `pwd-toto foo` | Error on stderr + hint, exit 1 |

### Platform behaviour

| Platform | `-L` (logical) | `-P` (physical) |
|---|---|---|
| Linux / WSL | `$PWD` if stat-valid, else `getcwd()` | `getcwd()` (symlinks resolved) |
| Windows (cmd / PowerShell) | `GetCurrentDirectoryA()` — path through symlink name | `GetFinalPathNameByHandleA` — resolves symlinks and junctions |
| Git Bash / MSYS2 | `$PWD` converted to `C:\...` when `MSYSTEM` is set | Same physical resolver as cmd/PowerShell |

In Git Bash, native `mklink` symlinks need the `$PWD` path for logical mode:
the shell passes `$PWD` as `C:/...` to native executables, and `-L` trusts
that value. `-P` always resolves to the real target directory.

The Win32-only build (`unistd.h` absent) uses `GetCurrentDirectoryA()` for
`-L` except in Git Bash/MSYS2, where `$PWD` is used when `MSYSTEM` is set.

`--help` anywhere in `argv` wins over `--version` and mode flags. Unknown
flags or extra positional arguments are rejected with an error.

**Manual symlink smoke — CMD/PowerShell (elevated shell or Developer Mode):**

```sh
mkdir C:\tmp\real
mklink /D C:\tmp\link C:\tmp\real
cd C:\tmp\link
./build/pwd-toto      # expect: C:\tmp\link
./build/pwd-toto -P   # expect: C:\tmp\real
```

**Manual symlink smoke — Git Bash (create link with native `mklink` first):**

```sh
# In CMD/PowerShell once: mklink /D C:\tmp\link C:\tmp\real
cd /c/tmp/link
./build/pwd-toto      # expect: C:\tmp\link
./build/pwd-toto -L   # expect: C:\tmp\link
./build/pwd-toto -P   # expect: C:\tmp\real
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
├── tests/
│   ├── test_runner.c
│   ├── test_path.h
│   ├── test_cwd_getcwd.c / .h
│   ├── test_cwd_logical.c / .h
│   ├── test_cwd_physical.c / .h
│   └── test_cwd_win_symlink_physical.c / .h
└── build/               — object/binary output; dirs via .gitkeep
    ├── pwd-toto
    └── tests/
        └── test_core
```

## Tests

`make test` runs four suites: POSIX `getcwd`, logical `$PWD`, physical
`stat` consistency, and native Windows symlink physical resolution. Builds
without `unistd.h` skip the POSIX suites (`SKIP:` lines). The Win32 symlink
suite skips when directory symlink creation is unavailable (Developer Mode or
admin required). MinGW builds accept both `/`-prefixed and native `C:\`
absolute paths in the POSIX suites.
