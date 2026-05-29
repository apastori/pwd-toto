# whoami-toto

GNU `whoami`-compatible command that prints the effective username of the
current process to stdout (one line plus newline via a single `write(2)`),
then exits immediately.

## Build

```sh
make              # release binary: whoami-toto
make debug        # whoami-toto-debug (ASan/UBSan)
make test         # build and run tests/test_core
make clean        # remove build artefacts
make install      # install to /usr/local/bin (Linux/macOS; may need sudo)
```

**Linux / WSL:**

```sh
make clean && make && make test
```

**Windows (Git Bash or MSYS2 UCRT64):**

```sh
pacman -S make mingw-w64-ucrt-x86_64-gcc   # once, in MSYS2 UCRT64
cd /path/to/whoami-toto
make clean && make && make test
```

The Makefile probes whether `<pwd.h>` is available from your compiler:

- **POSIX available** (typical on Linux/WSL): uses `getpwuid(geteuid())`.
- **No `pwd.h`** (typical Git Bash / minimal MinGW): uses `GetUserNameA()`
  and links `-ladvapi32`.

On Windows, the Makefile prefers `C:/msys64/ucrt64/bin/gcc` when present.
Put `/c/msys64/ucrt64/bin` early on `PATH` in Git Bash if `make` picks the
wrong compiler.

Produces a native Windows executable (`whoami-toto` or `whoami-toto.exe`)
that runs in UCRT64, Git Bash, cmd, and PowerShell.

## Usage

```sh
whoami-toto                  # print effective username
whoami-toto --help           # usage on stdout
whoami-toto --h              # same as --help
whoami-toto --version        # print version
whoami-toto --v              # same as --version
```

- No arguments: print the effective username (POSIX: same as `id -un`).
- `--help` / `--h` and `--version` / `--v` are recognised anywhere in
  `argv`. If both appear, help wins.
- Single-dash `-h` and `-v` are **not** supported (only `--h` and `--v`).
- Extra positional arguments produce an error on stderr and exit 1.

Under `sudo` or `su` on POSIX systems, the effective user may differ from
your login user. On Windows the name comes from the current process token
via `GetUserNameA()`.

## Exit codes

| Code | Meaning |
|------|---------|
| 0 | Success — username printed, or `--help` / `--version` |
| 1 | Error — extra operand, unresolvable user, or write failure |

Errors are written to stderr:

- System errors: `whoami-toto: <context>: <reason>` (e.g. `write`,
  `GetUserNameA` on Windows).
- Unresolvable UID (POSIX path only):
  `whoami-toto: cannot find name for user ID <uid>`.
- Extra operand: `whoami-toto: extra operand '<arg>'` plus a hint line.

## Layout

```
whoami-toto/
├── LICENSE.txt
├── c_version.txt
├── Makefile
├── README.md
├── include/
│   ├── whoami_toto.h
│   ├── whoami_toto_emit.h
│   └── whoami_toto_cli.h
├── src/
│   ├── main.c
│   ├── whoami_toto_emit.c
│   ├── whoami_toto_lookup.c
│   └── whoami_toto_cli.c
└── tests/
    ├── test_runner.c
    ├── test_lookup_root.c / .h
    ├── test_lookup_nobody.c / .h
    └── test_lookup_invalid_uid.c / .h
        → builds tests/test_core
```

On Windows builds without `pwd.h`, unit tests print `SKIP:` for POSIX-only
cases; `make test` still succeeds.
