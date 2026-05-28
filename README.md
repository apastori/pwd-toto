# whoami-toto

GNU `whoami`-compatible command that prints the effective username of the
current process to stdout in a single `write(2)`-based output path, then
exits immediately.

## Build

```sh
make              # release binary: whoami-toto
make debug        # whoami-toto-debug (ASan/UBSan)
make test         # build and run tests/test_core
make clean        # remove build artefacts
make install      # install to /usr/local/bin (may need sudo)
```

**Linux:**

```sh
make clean && make
```

**Windows (MSYS2 UCRT64):**

```sh
pacman -S make mingw-w64-ucrt-x86_64-gcc   # once
cd /path/to/whoami-toto
make clean && make
```

Produces a native Windows executable (`whoami-toto` or `whoami-toto.exe`)
that runs in the UCRT64 shell, Git Bash, cmd, and PowerShell.

## Usage

```sh
whoami-toto                  # print effective username
whoami-toto --help           # usage on stdout
whoami-toto --h              # same as --help
whoami-toto --version        # print version
whoami-toto --v              # same as --version
```

- No arguments: print the effective username (same as `id -un`).
- `--help` / `--h` and `--version` / `--v` are recognised anywhere in
  `argv`. If both appear, help wins.
- Single-dash `-h` / `-v` are **not** supported.
- Extra positional arguments produce an error on stderr and exit 1.

Under `sudo` or `su`, the effective user may differ from your login user.

## Exit codes

| Code | Meaning |
|------|---------|
| 0 | Success — username printed, or `--help` / `--version` |
| 1 | Error — extra operand, unresolvable UID, or write failure |

Errors are written to stderr as `whoami-toto: <context>: <reason>`.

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
