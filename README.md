<p align="center">
  <a href="https://zov-lang.pages.dev/about/brand/">
    <img src="https://zov-lang.pages.dev/assets/zovi/black-transparent/zovi-black-transparent-64.png#gh-light-mode-only" alt="Zovi, the Zov mascot" width="48" />
    <img src="https://zov-lang.pages.dev/assets/zovi/white-transparent/zovi-white-transparent-64.png#gh-dark-mode-only" alt="Zovi, the Zov mascot" width="48" />
  </a>
</p>

# zovfmt

Early-stage source formatter, written in [Zov](https://github.com/entropiee12/zov) with C interoperability for system calls. See the [specification](SPEC.md).

## Install

Download the archive for your system from [Releases](https://github.com/entropiee12/zovfmt/releases)
and verify it against `SHA256SUMS`. Extract it and put the archive's `bin`
directory on your `PATH`. The formatter also needs a Zov compiler with the v3 syntax view available; set `ZOV` or pass `--compiler PATH`.

| System | Archive suffix |
| --- | --- |
| Windows x86_64 | `windows-x86_64.tar.gz` |
| macOS Intel / Apple silicon | `macos-x86_64.tar.gz` / `macos-aarch64.tar.gz` |
| Linux x86_64 / ARM64 | `linux-x86_64.tar.gz` / `linux-aarch64.tar.gz` |

To build and install from a local checkout with Zov 0.10.0 or newer:

```sh
git clone https://github.com/entropiee12/zovfmt.git
zov pkg install ./zovfmt --prefix "$HOME/.local"
```

Add the prefix's `bin` directory to your `PATH`. On Windows, run the
source installation from MSYS2 MinGW64 with GCC, `make`, and coreutils
available. The installed `zovfmt.exe` also runs from PowerShell.

## Build

With Zov 0.10.0 or newer installed, run:

```sh
make
```

To select a compiler that is not on `PATH`:

```sh
make ZOV=/path/to/zov
```

## Use

```sh
./zovfmt
./zovfmt .
./zovfmt file.zov
./zovfmt --check file.zov
./zovfmt --diff file.zov
./zovfmt --compiler /path/to/zov file.zov
cat file.zov | ./zovfmt
cat file.zov | ./zovfmt --stdin-filepath file.zov
```

| Input or mode | Behavior |
| --- | --- |
| Explicit file | Format in place using atomic replacement. Preserve POSIX permissions and reject writes to Windows read-only files. |
| Directory | Recurse into directories and select `.zov` files. Skip symlinks. |
| No path or `.` | Format the configured root. With no path, piped or redirected input is formatted to stdout. |
| `--check` / `--diff` | Read-only. Diff goes to stdout, and diagnostics go to stderr. |
| `--compiler PATH` | Select the compiler used to validate syntax and compare token spans. Defaults to `ZOV` or `zov` on `PATH`. |

The formatter targets 100 columns and preserves token spelling, comments, C header paths, and assertion text. Before formatting, it asks the compiler to parse the source and compares compiler token spans with its comment-preserving lexer. The formatter still owns layout; the compiler owns syntax acceptance.

## Project configuration

Put `zovfmt.toml` in the directory where you run zovfmt. This repository
sets `root = "src"` so project formatting leaves test fixtures intact.
The compiler repo can scope formatting to its standard library:

```toml
root = "lib/std"
indent_width = 4
line_width = 100
```

| Key | Default | Accepted values |
| --- | --- | --- |
| `root` | `"."` | A relative path from the config file, with forward slashes and without `..` components. |
| `indent_width` | `4` | 1–16 spaces per indentation level. |
| `line_width` | `100` | A target of 20–240 columns. Some lines can exceed it. |

Use `zovfmt --check` to check the project, or `zovfmt --diff .` to preview
changes. Explicit paths other than `.` or `./` override the configured root.
Style settings also apply to stdin and explicit paths. Use `--stdin-filepath`
to label stdin diagnostics, and `--config PATH` to load a different file.

The config accepts these three top-level TOML keys, comments, plain decimal
integers, and single-line quoted paths without escapes. Unknown keys, duplicate
keys, and invalid values produce an error before formatting starts.

## Tests

| Check | Command |
| --- | --- |
| Smoke tests | `make test` |
| Compiler differential and idempotence | `python3 tests/corpus.py ../zov/zov` |

For the corpus check, clone this repository beside the Zov compiler repository.

Pull requests run the five-platform matrix using a pinned compiler.
Each job tests package installation, formatting compatibility, and the
unpacked release binary. The `Formatter CI` check passes after all five
jobs succeed. Windows platform tests require Python 3.11 or newer.
See the [grammar coverage audit](docs/grammar-coverage.md).

Version tags matching `zov.toml` trigger the same matrix and publish the
five tested archives, matching source, and SHA-256 checksums. Keep the CLI
version and package version in sync before tagging.

## AI usage

AI assisted with the initial design and implementation under maintainer direction.

See [CONTRIBUTING.md](CONTRIBUTING.md) for contribution and pull request standards.

## License

The formatter is licensed under [GPL-3.0-only](LICENSE). See [LICENSING.md](LICENSING.md) for component scope and third-party notices.

[Zovi brand guide](https://zov-lang.pages.dev/about/brand/)
